// SPDX-License-Identifier: GPL-2.0-only
/*
 * Copyright (c) 2026, Nazar Kompanets <xlie7669@gmail.com>
 */

#include <linux/auxiliary_bus.h>
#include <linux/devm-helpers.h>
#include <linux/module.h>
#include <linux/mutex.h>
#include <linux/nvmem-consumer.h>
#include <linux/pinctrl/consumer.h>
#include <linux/gpio.h>
#include <linux/of_device.h>
#include <linux/property.h>
#include <linux/math.h>
#include <linux/units.h>
#include <linux/sched/clock.h>
#include <linux/delay.h>
#include <linux/ktime.h>

#include "qcom_battmgr.h"
#include "oplus_battmgr.h"

enum adsp_voocphy_event {
	ADSP_VPHY_FAST_NOTIFY_PRESENT = 1,
	ADSP_VPHY_FAST_NOTIFY_ONGOING = 2,
	ADSP_VPHY_FAST_NOTIFY_ABSENT = 3,
	ADSP_VPHY_FAST_NOTIFY_FULL = 4,
	ADSP_VPHY_FAST_NOTIFY_BAD_CONNECTED = 5,
	ADSP_VPHY_FAST_NOTIFY_BATT_TEMP_OVER = 6,
	ADSP_VPHY_FAST_NOTIFY_BTB_TEMP_OVER = 7,
	ADSP_VPHY_FAST_NOTIFY_DUMMY_START = 8,
	ADSP_VPHY_FAST_NOTIFY_ADAPTER_COPYCAT = 9,
	ADSP_VPHY_FAST_NOTIFY_ERR_COMMU = 10,
	ADSP_VPHY_FAST_NOTIFY_SWITCH_TEMP_RANGE = 11,
	ADSP_VPHY_FAST_NOTIFY_COMMU_TIME_OUT = 12,
	ADSP_VPHY_FAST_NOTIFY_COMMU_CLK_ERR = 13,
	ADSP_VPHY_FAST_NOTIFY_COMMU_SEND_ERR = 14,
	ADSP_VPHY_FAST_NOTIFY_HW_VBATT_HIGH = 15,
	ADSP_VPHY_FAST_NOTIFY_HW_TBATT_HIGH = 16,
};

enum oplus_fastchg_notify_status {
	FAST_NOTIFY_UNKNOWN,
	FAST_NOTIFY_PRESENT,
	FAST_NOTIFY_ONGOING,
	FAST_NOTIFY_ABSENT,
	FAST_NOTIFY_FULL,
	FAST_NOTIFY_BAD_CONNECTED,
	FAST_NOTIFY_BATT_TEMP_OVER,
	FAST_NOTIFY_BTB_TEMP_OVER,
	FAST_NOTIFY_DUMMY_START,
	FAST_NOTIFY_ADAPTER_COPYCAT,
	FAST_NOTIFY_ERR_COMMU,
	FAST_NOTIFY_USER_EXIT,
	FAST_NOTIFY_SWITCH_TEMP_RANGE,
};

static const int usb_prop_map[];


static int write_property_id(struct battery_chg_dev *bcdev,
			struct psy_state *pst, u32 prop_id, u32 val)
{
	struct qcom_battmgr *battmgr = bcdev->battmgr;
	int ret;

	mutex_lock(&battmgr->lock);
	ret = qcom_battmgr_request_property(battmgr, pst->opcode_set, prop_id, val);
	mutex_unlock(&battmgr->lock);

	return ret;
}

static int read_property_id(struct battery_chg_dev *bcdev,
			struct psy_state *pst, u32 prop_id)
{
	struct qcom_battmgr *battmgr = bcdev->battmgr;
	int ret;

	mutex_lock(&battmgr->lock);
	ret = qcom_battmgr_request_property(battmgr, pst->opcode_get, prop_id, 0);
	mutex_unlock(&battmgr->lock);

	return ret;
}

static int oem_read_buffer(struct battery_chg_dev *bcdev)
{
	struct qcom_battmgr *battmgr = bcdev->battmgr;

	struct oem_read_buffer_req_msg req_msg = {
		.data_size = sizeof(bcdev->read_buffer_dump.data_buffer),
		.hdr.owner = cpu_to_le32(PMIC_GLINK_OWNER_BATTMGR),
		.hdr.type = cpu_to_le32(PMIC_GLINK_REQ_RESP),
		.hdr.opcode = cpu_to_le32(OEM_OPCODE_READ_BUFFER),
	};

	// pr_err("oem_read_buffer\n");

	int ret;

	mutex_lock(&battmgr->lock);
	ret = qcom_battmgr_request(battmgr, &req_msg, sizeof(req_msg));
	mutex_unlock(&battmgr->lock);

	return ret;
}

static void handle_oem_read_buffer(struct battery_chg_dev *bcdev,
	const struct oem_read_buffer_resp_msg *resp_msg, size_t len)
{
	u32 buf_len;

	/*pr_err("correct length received: %zu expected: %u\n", len,
		sizeof(bcdev->read_buffer_dump));*/

	if (len != sizeof(*resp_msg)) {
		pr_err("Incorrect OEM response length: %zu expected: %zu\n", len,
		       sizeof(*resp_msg));
		bcdev->battmgr->error = -EINVAL;
		complete(&bcdev->battmgr->ack);
		return;
	}

	buf_len = resp_msg->data_size;
	if (buf_len > sizeof(bcdev->read_buffer_dump.data_buffer)) {
		pr_err("Incorrect buffer length: %u\n", buf_len);
		bcdev->battmgr->error = -EINVAL;
		complete(&bcdev->battmgr->ack);
		return;
	}

	/*pr_err("buf length: %u\n", buf_len);*/
	if (buf_len == 0) {
		pr_err("Incorrect buffer length: %u\n", buf_len);
		bcdev->battmgr->error = -EINVAL;
		complete(&bcdev->battmgr->ack);
		return;
	}
	memcpy(bcdev->read_buffer_dump.data_buffer, resp_msg->data_buffer, buf_len);
	bcdev->read_buffer_size = buf_len;
	complete(&bcdev->oem_read_ack);
	bcdev->battmgr->error = 0;
	complete(&bcdev->battmgr->ack);

}

static int oplus_ap_init_adsp_gague(struct battery_chg_dev *bcdev)
{
	int rc = 0;
	struct psy_state *pst = &bcdev->psy_list[PSY_TYPE_BATTERY];

	rc = write_property_id(bcdev, pst, BATT_ADSP_GAUGE_INIT, 1);
	if (rc)
		chg_err("init adsp gague fail, rc=%d\n", rc);
	else
		chg_err("init adsp gague sucess.");

	return rc;
}

static int smbchg_charging_enable(struct battery_chg_dev *bcdev)
{
	int rc = 0;
	struct psy_state *pst = &bcdev->psy_list[PSY_TYPE_BATTERY];

	mutex_lock(&bcdev->chg_en_lock);
	rc = write_property_id(bcdev, pst, BATT_CHG_EN, 1);
	if (rc)
		chg_err("set enable charging fail, rc=%d\n", rc);
	else {
		bcdev->chg_en = true;
		chg_err("set enable charging sucess.");
	}
	mutex_unlock(&bcdev->chg_en_lock);

	return rc;
}

static int smbchg_charging_disable(struct battery_chg_dev *bcdev)
{
	struct psy_state *pst = &bcdev->psy_list[PSY_TYPE_BATTERY];
	int ret;

	mutex_lock(&bcdev->chg_en_lock);
	ret = write_property_id(bcdev, pst, BATT_CHG_EN, 0);
	if (!ret)
		bcdev->chg_en = false;
	mutex_unlock(&bcdev->chg_en_lock);

	return ret;
}

static int oplus_adsp_voocphy_enable(struct battery_chg_dev *bcdev, bool enable)
{
	int rc = 0;
	struct psy_state *pst = &bcdev->psy_list[PSY_TYPE_USB];

	rc = write_property_id(bcdev, pst, USB_VOOCPHY_ENABLE, enable);
	if (rc) {
		chg_err("set enable adsp voocphy fail, rc=%d\n", rc);
	} else {
		chg_err("set enable adsp voocphy success, rc=%d\n", rc);
	}

	return rc;
}

static bool fg_bq27541_get_battery_authenticate(struct battery_chg_dev *bcdev)
{
	int rc = 0;

	struct psy_state *pst = &bcdev->psy_list[PSY_TYPE_BATTERY];

	rc = read_property_id(bcdev, pst, BATT_BATTERY_AUTH);
	if (rc < 0) {
		chg_err("read battery auth fail, rc=%d\n", rc);
		return false;
	}
	chg_err("read battery auth success, auth=%d\n", pst->prop[BATT_BATTERY_AUTH]);

	return pst->prop[BATT_BATTERY_AUTH];
}

static int qpnp_get_prop_charger_voltage_now(struct battery_chg_dev *bcdev)
{
	struct psy_state *pst = &bcdev->psy_list[PSY_TYPE_USB];
	int ret;

	ret = read_property_id(bcdev, pst, USB_VOLT_NOW);
	if (ret) {
		chg_err("read usb vbus_volt fail, ret=%d\n", ret);
		return 0;
	}

	return pst->prop[USB_VOLT_NOW];
}

static int smbchg_lcm_en(struct battery_chg_dev *bcdev, int en)
{
	struct psy_state *pst = &bcdev->psy_list[PSY_TYPE_USB];
	int ret;

	ret = write_property_id(bcdev, pst, USB_POWER_SUPPLY_RELEASE_FIXED_FREQUENCE, en);
	if (ret)
		pr_err("set lcm to %u error, ret=%d\n", en, ret);
	else
		pr_info("set lcm to %d \n", en);

	return ret;
}

static int smbchg_usb_suspend_enable(struct battery_chg_dev *bcdev)
{
	int rc = 0;
	int prop_id = 0;
	struct psy_state *pst = &bcdev->psy_list[PSY_TYPE_USB];

	prop_id = usb_prop_map[POWER_SUPPLY_PROP_INPUT_CURRENT_LIMIT];
	rc = write_property_id(bcdev, pst, prop_id, 0);
	if (rc)
		chg_err("set suspend fail, rc=%d\n", rc);
	else {
		bcdev->usb_suspended = true;
		chg_err("set chg suspend\n");
	}

	return rc;
}

static int smbchg_usb_suspend_disable(struct battery_chg_dev *bcdev)
{
	int rc = 0;
	int prop_id = 0;
	struct psy_state *pst = &bcdev->psy_list[PSY_TYPE_USB];

	prop_id = usb_prop_map[POWER_SUPPLY_PROP_INPUT_CURRENT_LIMIT];
	rc = write_property_id(bcdev, pst, prop_id, 0xFFFFFFFF);
	if (rc)
		chg_err("set unsuspend to fail, rc=%d\n", rc);
	else {
		bcdev->usb_suspended = false;
		chg_err("set chg unsuspend\n");
	}

	return rc;
}

static int smbchg_set_fastchg_current_raw(struct battery_chg_dev *bcdev, int current_ma)
{
	int rc = 0;

	struct psy_state *pst = &bcdev->psy_list[PSY_TYPE_BATTERY];

	rc = write_property_id(bcdev, pst, BATT_CHG_CTRL_LIM, current_ma * 1000);
	if (rc)
		chg_err("set fcc to %d mA fail, rc=%d\n", current_ma, rc);
	else
		chg_err("set fcc to %d mA\n", current_ma);

	return rc;
}

static int opchg_get_charger_type(struct battery_chg_dev *bcdev)
{
	int rc;
	int charger_type = POWER_SUPPLY_TYPE_UNKNOWN;
	struct psy_state *pst = &bcdev->psy_list[PSY_TYPE_USB];
	struct oplus_chg_chip *chip = bcdev->chip;

	if (!chip) {
		return POWER_SUPPLY_TYPE_UNKNOWN;
	}

	if (!chip->charger_exist) {
		return POWER_SUPPLY_TYPE_UNKNOWN;
	}


	rc = read_property_id(bcdev, pst, USB_TYPE);
	if (rc < 0) {
		chg_err("read usb charger_type fail, rc=%d\n", rc);
		goto get_type_done;
	}
	switch (pst->prop[USB_TYPE]) {
	case POWER_SUPPLY_USB_TYPE_UNKNOWN:
		charger_type = POWER_SUPPLY_TYPE_UNKNOWN;
		break;
	case POWER_SUPPLY_USB_TYPE_SDP:
		charger_type = POWER_SUPPLY_TYPE_USB;
		break;
	case POWER_SUPPLY_USB_TYPE_CDP:
		charger_type = POWER_SUPPLY_TYPE_USB_CDP;
		break;
	case POWER_SUPPLY_USB_TYPE_DCP:
		charger_type = POWER_SUPPLY_TYPE_USB_DCP;
		break;
	case POWER_SUPPLY_USB_TYPE_PD_SDP:
		charger_type = POWER_SUPPLY_TYPE_USB_PD_SDP;
		break;
	default:
		charger_type = POWER_SUPPLY_TYPE_USB_DCP;
		break;
	}

get_type_done:
	if (bcdev->pd_svooc)
		charger_type = POWER_SUPPLY_TYPE_USB_DCP;

	// if (chip && chip->wireless_support &&
	// 		(oplus_wpc_get_wireless_charge_start() == true || oplus_chg_is_wls_present()))
	// 	charger_type = POWER_SUPPLY_TYPE_WIRELESS;
	return charger_type;
}

static void oplus_adsp_voocphy_turn_off(struct battery_chg_dev *bcdev)
{
	struct oplus_voocphy_manager *chip = bcdev->voocphy_chip;

	if (!chip)
		return;

	chg_info("oplus_adsp_voocphy_turn_off\n");

	chip->fastchg_dummy_start = false;
	chip->fastchg_ing = false;
	chip->fastchg_start = false;
	chip->fastchg_to_normal = false;
	chip->fastchg_to_warm = false;
	chip->fast_chg_type = FASTCHG_CHARGER_TYPE_UNKOWN;

	if (bcdev->chip->stop_chg == 0)
		smbchg_usb_suspend_enable(bcdev);
	else
		smbchg_usb_suspend_disable(bcdev);
}

static void oplus_first_enable_adsp_voocphy(struct battery_chg_dev *bcdev)
{
	if (!bcdev->voocphy_chip || !bcdev->chip)
		return;

	if (!bcdev->chip->first_enabled_adspvoocphy) {
		bcdev->chip->first_enabled_adspvoocphy = true;
		oplus_adsp_voocphy_turn_off(bcdev);
		smbchg_usb_suspend_enable(bcdev);
		msleep(1500);
		smbchg_usb_suspend_disable(bcdev);
		return;
	}
}

static void oplus_adsp_voocphy_clear_status(struct oplus_voocphy_manager *voocphy_chip)
{
	if (!voocphy_chip)
		return;

	voocphy_chip->fastchg_dummy_start = false;
	voocphy_chip->btb_temp_over = false;
	voocphy_chip->vbatt_ovp_status = false;
	voocphy_chip->fastchg_ing = false;
	voocphy_chip->fastchg_start = false;
	voocphy_chip->fastchg_to_normal = false;
	voocphy_chip->fastchg_to_warm = false;
	voocphy_chip->adspvoocphy_fastchg_start = false;
	voocphy_chip->fastchg_notify_status = FAST_NOTIFY_UNKNOWN;
	voocphy_chip->adsp_voocphy_rx_data = 0;
	voocphy_chip->fast_chg_type = FASTCHG_CHARGER_TYPE_UNKOWN;
}

static void oplus_adsp_voocphy_handle_status(struct battery_chg_dev *bcdev,
					     int event)
{
	struct oplus_voocphy_manager *chip = bcdev->voocphy_chip;
	int status = event & 0xff;
	int reason = (event >> 16) & 0xff;

	chip->adsp_voocphy_rx_data = status;
	chip->adspvoocphy_fastchg_start = status == ADSP_VPHY_FAST_NOTIFY_PRESENT;
	if (status != ADSP_VPHY_FAST_NOTIFY_PRESENT) {
		bcdev->adsp_voocphy_err_check = false;
		cancel_delayed_work(&bcdev->adsp_voocphy_err_work);
	}

	switch (status) {
	case ADSP_VPHY_FAST_NOTIFY_PRESENT:
		chip->fastchg_start = true;
		chip->fastchg_to_warm = false;
		chip->fastchg_dummy_start = false;
		chip->fastchg_to_normal = false;
		chip->fastchg_ing = false;
		chip->btb_temp_over = false;
		chip->vbatt_ovp_status = false;
		chip->fast_chg_type = (event >> 8) & 0x7f;
		chip->last_fast_chg_type = chip->fast_chg_type;
		chip->fastchg_notify_status = FAST_NOTIFY_PRESENT;
		break;
	case ADSP_VPHY_FAST_NOTIFY_DUMMY_START:
		chip->fastchg_start = false;
		chip->fastchg_to_warm = false;
		chip->fastchg_dummy_start = true;
		chip->fastchg_to_normal = false;
		chip->fastchg_ing = false;
		chip->vbatt_ovp_status = false;
		chip->fast_chg_type = (event >> 8) & 0x7f;
		chip->last_fast_chg_type = chip->fast_chg_type;
		chip->fastchg_notify_status = FAST_NOTIFY_DUMMY_START;
		break;
	case ADSP_VPHY_FAST_NOTIFY_ONGOING:
		chip->fastchg_ing = true;
		if (!chip->fast_chg_type) {
			chip->fastchg_start = true;
			if (!read_property_id(bcdev,
					     &bcdev->psy_list[PSY_TYPE_USB],
					     USB_VOOC_FAST_CHG_TYPE))
				chip->fast_chg_type =
					bcdev->psy_list[PSY_TYPE_USB].prop[
						USB_VOOC_FAST_CHG_TYPE] & 0x7f;
		}
		chip->fastchg_notify_status = FAST_NOTIFY_ONGOING;
		if (bcdev->chip->stop_chg == 0) {
			smbchg_charging_disable(bcdev);
			smbchg_usb_suspend_enable(bcdev);
		}
		break;
	case ADSP_VPHY_FAST_NOTIFY_BATT_TEMP_OVER:
		chip->fastchg_start = false;
		chip->fastchg_to_warm = true;
		chip->fastchg_dummy_start = false;
		chip->fastchg_to_normal = false;
		chip->fastchg_ing = false;
		chip->btb_temp_over = false;
		chip->fastchg_notify_status = FAST_NOTIFY_BATT_TEMP_OVER;
		smbchg_usb_suspend_disable(bcdev);
		break;
	case ADSP_VPHY_FAST_NOTIFY_FULL:
	case ADSP_VPHY_FAST_NOTIFY_BAD_CONNECTED:
		chip->fastchg_start = false;
		chip->fastchg_to_warm = false;
		chip->fastchg_dummy_start = false;
		chip->fastchg_to_normal = true;
		chip->fastchg_ing = false;
		chip->btb_temp_over = (reason == ADSP_VPHY_FAST_NOTIFY_HW_TBATT_HIGH ||
				       reason == ADSP_VPHY_FAST_NOTIFY_BTB_TEMP_OVER) &&
				      ((event >> 8) & 0xff) == 0x01;
		chip->vbatt_ovp_status = reason == ADSP_VPHY_FAST_NOTIFY_HW_VBATT_HIGH &&
				  ((event >> 8) & 0xff) == 0x02;
		chip->fastchg_notify_status = status == ADSP_VPHY_FAST_NOTIFY_FULL ?
			FAST_NOTIFY_FULL : FAST_NOTIFY_BAD_CONNECTED;
		smbchg_usb_suspend_disable(bcdev);
		break;
	case ADSP_VPHY_FAST_NOTIFY_SWITCH_TEMP_RANGE:
		if (!chip->fast_chg_type)
			break;
		chip->fastchg_start = false;
		chip->fastchg_to_warm = false;
		chip->fastchg_dummy_start = true;
		chip->fastchg_to_normal = false;
		chip->fastchg_ing = false;
		chip->fastchg_notify_status = FAST_NOTIFY_SWITCH_TEMP_RANGE;
		chip->fast_chg_type = FASTCHG_CHARGER_TYPE_UNKOWN;
		bcdev->chip->charger_type = POWER_SUPPLY_TYPE_UNKNOWN;
		smbchg_usb_suspend_disable(bcdev);
		break;
	case ADSP_VPHY_FAST_NOTIFY_ERR_COMMU:
	case ADSP_VPHY_FAST_NOTIFY_COMMU_TIME_OUT:
	case ADSP_VPHY_FAST_NOTIFY_COMMU_SEND_ERR:
	case ADSP_VPHY_FAST_NOTIFY_HW_VBATT_HIGH:
	case ADSP_VPHY_FAST_NOTIFY_HW_TBATT_HIGH:
		chip->fastchg_start = false;
		chip->fastchg_to_warm = false;
		chip->fastchg_dummy_start = false;
		chip->fastchg_to_normal = false;
		chip->fastchg_ing = false;
		chip->fast_chg_type = FASTCHG_CHARGER_TYPE_UNKOWN;
		chip->btb_temp_over = status == ADSP_VPHY_FAST_NOTIFY_HW_TBATT_HIGH &&
				      ((event >> 8) & 0xff) == 0x01;
		chip->vbatt_ovp_status = status == ADSP_VPHY_FAST_NOTIFY_HW_VBATT_HIGH &&
				  ((event >> 8) & 0xff) == 0x02;
		chip->fastchg_notify_status = status == ADSP_VPHY_FAST_NOTIFY_ERR_COMMU ?
			FAST_NOTIFY_ERR_COMMU : FAST_NOTIFY_ABSENT;
		bcdev->chip->charger_type = POWER_SUPPLY_TYPE_UNKNOWN;
		smbchg_usb_suspend_disable(bcdev);
		if (status == ADSP_VPHY_FAST_NOTIFY_ERR_COMMU ||
		    status == ADSP_VPHY_FAST_NOTIFY_COMMU_TIME_OUT)
			mod_delayed_work(system_wq, &bcdev->update_work, 0);
		break;
	case ADSP_VPHY_FAST_NOTIFY_COMMU_CLK_ERR:
		chip->fastchg_start = false;
		chip->fastchg_to_warm = false;
		chip->fastchg_dummy_start = false;
		chip->fastchg_to_normal = false;
		chip->fastchg_ing = false;
		chip->fast_chg_type = FASTCHG_CHARGER_TYPE_UNKOWN;
		chip->fastchg_notify_status = FAST_NOTIFY_ABSENT;
		bcdev->chip->charger_type = POWER_SUPPLY_TYPE_UNKNOWN;
		mod_delayed_work(system_wq,
				 &bcdev->adsp_voocphy_check_charger_out_work,
				 msecs_to_jiffies(3000));
		break;
	case ADSP_VPHY_FAST_NOTIFY_ADAPTER_COPYCAT:
		chip->fastchg_start = false;
		chip->fastchg_to_warm = false;
		chip->fastchg_dummy_start = false;
		chip->fastchg_to_normal = true;
		chip->fastchg_ing = false;
		chip->fastchg_notify_status = FAST_NOTIFY_ADAPTER_COPYCAT;
		break;
	default:
		chip->fastchg_start = false;
		chip->fastchg_to_warm = false;
		chip->fastchg_dummy_start = false;
		chip->fastchg_to_normal = false;
		chip->fastchg_ing = false;
		chip->fast_chg_type = FASTCHG_CHARGER_TYPE_UNKOWN;
		chip->btb_temp_over = false;
		chip->fastchg_notify_status = FAST_NOTIFY_UNKNOWN;
		smbchg_usb_suspend_disable(bcdev);
		break;
	}

	power_supply_changed(bcdev->battmgr->bat_psy);
}

static void oplus_adsp_voocphy_status_work(struct work_struct *work)
{
	struct battery_chg_dev *bcdev = container_of(to_delayed_work(work),
							     struct battery_chg_dev,
							     adsp_voocphy_status_work);
	struct psy_state *pst = &bcdev->psy_list[PSY_TYPE_USB];
	int ret;

	ret = read_property_id(bcdev, pst, USB_VOOCPHY_STATUS);
	if (ret < 0) {
		dev_err(bcdev->dev, "failed to read VOOC status: %d\n", ret);
		return;
	}

	oplus_adsp_voocphy_handle_status(bcdev, pst->prop[USB_VOOCPHY_STATUS]);
}

static void oplus_adsp_voocphy_check_charger_out_work(struct work_struct *work)
{
	struct battery_chg_dev *bcdev = container_of(to_delayed_work(work),
							     struct battery_chg_dev,
							     adsp_voocphy_check_charger_out_work);
	struct oplus_voocphy_manager *chip = bcdev->voocphy_chip;
	struct psy_state *pst = &bcdev->psy_list[PSY_TYPE_USB];
	int ret;

	ret = read_property_id(bcdev, pst, USB_VOLT_NOW);
	if (ret < 0) {
		dev_err(bcdev->dev, "failed to read USB voltage: %d\n", ret);
		return;
	}

	if (pst->prop[USB_VOLT_NOW] < 2000000) {
		chip->fastchg_dummy_start = false;
		chip->fastchg_notify_status = ADSP_VPHY_FAST_NOTIFY_ABSENT;
		power_supply_changed(bcdev->battmgr->bat_psy);
	}
}

static int oplus_adsp_voocphy_reset_again(struct battery_chg_dev *bcdev)
{
	return write_property_id(bcdev, &bcdev->psy_list[PSY_TYPE_USB],
				 USB_VOOCPHY_RESET_AGAIN, 1);
}

static void oplus_unsuspend_usb_work(struct work_struct *work)
{
	struct battery_chg_dev *bcdev = container_of(to_delayed_work(work),
							     struct battery_chg_dev,
							     unsuspend_usb_work);

	smbchg_usb_suspend_disable(bcdev);
	power_supply_changed(bcdev->battmgr->usb_psy);
}

static void oplus_chg_status_send_work(struct work_struct *work)
{
	struct battery_chg_dev *bcdev = container_of(to_delayed_work(work),
							     struct battery_chg_dev,
							     chg_status_send_work);
	bool charging = bcdev->chg_en && !bcdev->usb_suspended &&
		!bcdev->adsp_notify_ap_suspend;

	write_property_id(bcdev, &bcdev->psy_list[PSY_TYPE_BATTERY],
			  BATT_SEND_CHG_STATUS, charging);
}

static void oplus_adsp_voocphy_err_work(struct work_struct *work)
{
	struct battery_chg_dev *bcdev = container_of(to_delayed_work(work),
							     struct battery_chg_dev,
							     adsp_voocphy_err_work);

	if (!bcdev->adsp_voocphy_err_check || bcdev->voocphy_chip->fastchg_ing)
		return;

	bcdev->adsp_voocphy_err_check = false;
	smbchg_charging_disable(bcdev);
	smbchg_usb_suspend_enable(bcdev);
	msleep(1000);
	if (bcdev->chip->charger_exist && !bcdev->chip->stop_chg) {
		smbchg_usb_suspend_disable(bcdev);
		smbchg_charging_enable(bcdev);
		oplus_adsp_voocphy_reset_again(bcdev);
	}
}

static void oplus_cid_status_change_work(struct work_struct *work)
{
	struct battery_chg_dev *bcdev = container_of(to_delayed_work(work),
							     struct battery_chg_dev,
							     cid_status_change_work);
	struct psy_state *pst = &bcdev->psy_list[PSY_TYPE_USB];
	int ret;

	ret = read_property_id(bcdev, pst, USB_CID_STATUS);
	if (ret < 0) {
		dev_err(bcdev->dev, "failed to read charger ID status: %d\n", ret);
		return;
	}

	bcdev->cid_status = !!pst->prop[USB_CID_STATUS];
	bcdev->oplus.usb.cid_status = bcdev->cid_status;
	power_supply_changed(bcdev->battmgr->usb_psy);
}

static void oplus_typec_state_change_work(struct work_struct *work)
{
	struct battery_chg_dev *bcdev = container_of(to_delayed_work(work),
							     struct battery_chg_dev,
							     typec_state_change_work);
	struct psy_state *pst = &bcdev->psy_list[PSY_TYPE_USB];
	int ret;

	ret = read_property_id(bcdev, pst, USB_TYPEC_CC_ORIENTATION);
	if (ret < 0)
		return;
	bcdev->oplus.usb.typec_cc_orientation = pst->prop[USB_TYPEC_CC_ORIENTATION];

	ret = read_property_id(bcdev, pst, USB_TYPEC_MODE);
	if (ret < 0)
		return;
	bcdev->oplus.usb.typec_mode = pst->prop[USB_TYPEC_MODE];

	ret = read_property_id(bcdev, pst, USB_TYPEC_SINKONLY);
	if (ret < 0)
		return;
	bcdev->oplus.usb.typec_mode_sinkonly = pst->prop[USB_TYPEC_SINKONLY];

	power_supply_changed(bcdev->battmgr->usb_psy);
}

static void oplus_otg_init_status_func(struct work_struct *work)
{
	struct battery_chg_dev *bcdev = container_of(work,
							     struct battery_chg_dev,
							     otg_init_work.work);
	struct psy_state *usb = &bcdev->psy_list[PSY_TYPE_USB];
	int tries = 20;
	int rc;

	if (bcdev->otg_boost_src == OTG_BOOST_SOURCE_EXTERNAL) {
		while (tries-- && !READ_ONCE(bcdev->battmgr->wls_psy))
			msleep(500);

		if (!READ_ONCE(bcdev->battmgr->wls_psy)) {
			dev_warn(bcdev->dev,
				 "wireless power supply unavailable; deferring OTG init\n");
			return;
		}
	}

	rc = write_property_id(bcdev, usb, USB_OTG_AP_ENABLE, 1);
	if (rc < 0) {
		dev_err(bcdev->dev, "failed to initialize AP OTG: %d\n", rc);
		return;
	}

	rc = read_property_id(bcdev, usb, USB_CID_STATUS);
	if (!rc) {
		bcdev->cid_status = !!usb->prop[USB_CID_STATUS];
		bcdev->oplus.usb.cid_status = bcdev->cid_status;
	}

	dev_dbg(bcdev->dev, "initialized AP OTG (wireless wait tries left: %d)\n",
		tries);
}


static int oplus_chg_update_slow(struct oplus_chg_chip *chip)
{
	int ibat_sum = 0;
	int ibat_average;
	bool slow = 0;
	int i;

	for (i = 0; i < (ARRAY_SIZE(chip->ibat_save) - 1); i++) {
		chip->ibat_save[i] = chip->ibat_save[i + 1];
		ibat_sum += chip->ibat_save[i];
	}
	// if (oplus_switching_support_parallel_chg() && chip->sub_batt_temperature != FG_I2C_ERROR) {
	// 	chip->ibat_save[i] = chip->icharging + chip->sub_batt_icharging;
	// } else
		chip->ibat_save[i] = chip->icharging;
	ibat_sum += chip->ibat_save[i];
	ibat_average = ibat_sum / ARRAY_SIZE(chip->ibat_save);


	slow = !(/*(chip->wireless_support && oplus_wpc_get_wireless_charge_start() == true) || */ chip->charger_exist ||
		 (ibat_average >= 500) || (chip->soc <= 15) || (chip->tbatt_temp >= 500) || (chip->soc >= 90));

	pr_debug("ibat_average = %d, slow = %d\n", ibat_average, slow);

	return slow ? OPLUS_CHG_UPDATE_NO_CHARGE_INTERVAL_SEC : OPLUS_CHG_UPDATE_INTERVAL_SEC;
}

static void lcm_frequency_ctrl(struct work_struct *work)
{
	struct delayed_work *dwork = to_delayed_work(work);
	struct battery_chg_dev *bcdev = container_of(dwork, struct battery_chg_dev, ctrl_lcm_frequency);
	static int lcm_en_flag = LCM_EN_DEAFULT;
	struct oplus_chg_chip *chip = bcdev->chip;
	static int check_count = 0;

	if (!chip)
		return;

	check_count++;
	if (check_count > LCM_CHECK_COUNT) {
		lcm_en_flag = LCM_EN_DEAFULT;
		check_count = 0;
	}

	if (qpnp_get_prop_charger_voltage_now(bcdev) > 2500000 /* || oplus_chg_is_wls_present() */) {
		if (chip->sw_full /* || oplus_pps_get_ffc_started() == true */ || chip->hw_full_by_sw || !bcdev->chg_en) {
			if (lcm_en_flag != LCM_EN_ENABLE) {
				lcm_en_flag = LCM_EN_ENABLE;
				smbchg_lcm_en(bcdev, true);
				pr_info("lcm_en_flag:%d\n", lcm_en_flag);
			}
		} else {
			if (lcm_en_flag != LCM_EN_DISABLE) {
				lcm_en_flag = LCM_EN_DISABLE;
				smbchg_lcm_en(bcdev, false);
				pr_info(" lcm_en_flag:%d\n", lcm_en_flag);
			}
		}

		mod_delayed_work(system_highpri_wq, &bcdev->ctrl_lcm_frequency,
						 5000);
	} else {
			if (lcm_en_flag != LCM_EN_ENABLE) {
				lcm_en_flag = LCM_EN_ENABLE;
				smbchg_lcm_en(bcdev, true);
				pr_info(" lcm_en_flag:%d\n", lcm_en_flag);
			}
	}
}

static void oplus_hvdcp_disable_work(struct work_struct *work)
{
	struct battery_chg_dev *bcdev = container_of(to_delayed_work(work),
							     struct battery_chg_dev,
							     hvdcp_disable_work);
	struct psy_state *pst = &bcdev->psy_list[PSY_TYPE_USB];

	if (!read_property_id(bcdev, pst, USB_IN_STATUS) &&
	    !pst->prop[USB_IN_STATUS])
		bcdev->hvdcp_disable = false;
}

/* Refresh the wired charger state and apply the input/charge limits. */
static int oplus_charger_detect_check(struct battery_chg_dev *bcdev)
{
	struct oplus_chg_chip *chip = bcdev->chip;
	struct psy_state *usb = &bcdev->psy_list[PSY_TYPE_USB];
	int adap_type, online, rc;
	int icl_ua, fcc_ua;

	rc = read_property_id(bcdev, usb, USB_ONLINE);
	if (rc < 0)
		return rc;

	online = !!usb->prop[USB_ONLINE];
	bcdev->usb_in_status = !!online;
	chip->charger_exist = bcdev->usb_in_status;
	if (!online) {
		chip->charger_type = POWER_SUPPLY_TYPE_UNKNOWN;
		chip->real_charger_type = POWER_SUPPLY_TYPE_UNKNOWN;
		chip->charger_subtype = 0;
		chip->pd_svooc = false;
		bcdev->pd_svooc = false;
		if (bcdev->charge_configured) {
			rc = smbchg_charging_disable(bcdev);
			if (rc < 0)
				return rc;
			rc = oplus_adsp_voocphy_enable(bcdev, false);
			if (rc < 0)
				return rc;
			bcdev->charge_configured = false;
		}
		oplus_adsp_voocphy_clear_status(bcdev->voocphy_chip);
		return 0;
	}

	msleep(500);

	rc = read_property_id(bcdev, usb, USB_ADAP_TYPE);
	if (rc < 0)
		return rc;
	adap_type = usb->prop[USB_ADAP_TYPE];
	chip->real_charger_type = opchg_get_charger_type(bcdev);
	chip->charger_type = bcdev->pd_svooc ? POWER_SUPPLY_TYPE_USB_DCP :
		chip->real_charger_type;

	if (bcdev->charge_configured)
		return 0;

	switch (adap_type) {
	case POWER_SUPPLY_USB_TYPE_PD:
	case POWER_SUPPLY_USB_TYPE_PD_DRP:
	case POWER_SUPPLY_USB_TYPE_PD_PPS:
	case POWER_SUPPLY_USB_TYPE_PD_SDP:
		chip->pd_volt = PDO_9V;
		icl_ua = PDO_3A * 1000;
		fcc_ua = PDO_3A * 1000;
		rc = write_property_id(bcdev,
				      &bcdev->psy_list[PSY_TYPE_BATTERY],
				      BATT_SET_PDO, chip->pd_volt);
		if (rc < 0)
			return rc;
		break;
	case POWER_SUPPLY_USB_TYPE_DCP:
		icl_ua = 7300000;
		fcc_ua = 7300000;
		break;
	case POWER_SUPPLY_USB_TYPE_CDP:
		icl_ua = 1500000;
		fcc_ua = 1500000;
		break;
	case POWER_SUPPLY_USB_TYPE_C:
		icl_ua = 1500000;
		fcc_ua = 2000000;
		break;
	case POWER_SUPPLY_USB_TYPE_SDP:
	default:
		icl_ua = 500000;
		fcc_ua = 500000;
		break;
	}

	rc = write_property_id(bcdev, usb, USB_INPUT_CURR_LIMIT, icl_ua);
	if (rc < 0)
		return rc;
	rc = smbchg_charging_enable(bcdev);
	if (rc < 0)
		return rc;
	if (adap_type == POWER_SUPPLY_USB_TYPE_DCP)
		rc = oplus_adsp_voocphy_enable(bcdev, true);
	else
		rc = smbchg_set_fastchg_current_raw(bcdev,
						    DIV_ROUND_CLOSEST(fcc_ua, 1000));
	if (!rc)
		bcdev->charge_configured = true;

	return rc;
}

/* Read the PMIC gauge, with the OEM ADSP gauge as the downstream fallback. */
static int oplus_chg_get_battery_data(struct battery_chg_dev *bcdev)
{
	struct oplus_chg_chip *chip = bcdev->chip;
	struct psy_state *bat = &bcdev->psy_list[PSY_TYPE_BATTERY];
	int rc, value;

	rc = read_property_id(bcdev, bat, BATT_CAPACITY);
	if (rc < 0)
		return rc;
	chip->soc = DIV_ROUND_CLOSEST(bat->prop[BATT_CAPACITY], 100);
	rc = read_property_id(bcdev, bat, BATT_TEMP);
	if (rc < 0)
		return rc;
	chip->tbatt_temp = DIV_ROUND_CLOSEST(bat->prop[BATT_TEMP], 10);
	rc = read_property_id(bcdev, bat, BATT_CURR_NOW);
	if (rc < 0)
		return rc;
	chip->icharging = DIV_ROUND_CLOSEST((s32)bat->prop[BATT_CURR_NOW], 1000);
	rc = read_property_id(bcdev, bat, BATT_VOLT_NOW);
	if (rc < 0)
		return rc;
	chip->batt_volt = DIV_ROUND_CLOSEST(bat->prop[BATT_VOLT_NOW], 1000);

	/* The OEM buffer is populated in bytes and includes the Oplus ADSP fields. */
	rc = oem_read_buffer(bcdev);
	if (rc < 0)
		return 0;
	if (bcdev->read_buffer_size >= 4 * sizeof(u32)) {
		value = bcdev->read_buffer_dump.data_buffer[3];
		if (value <= 10000)
			chip->soc = DIV_ROUND_CLOSEST(value, 100);
		chip->tbatt_temp = bcdev->read_buffer_dump.data_buffer[0];
		chip->icharging = DIV_ROUND_CLOSEST(
			(s32)bcdev->read_buffer_dump.data_buffer[1], 1000);
		chip->batt_volt = DIV_ROUND_CLOSEST(
			bcdev->read_buffer_dump.data_buffer[2], 1000);
		if (bcdev->read_buffer_size >= 14 * sizeof(u32)) {
			chip->batt_volt_max = DIV_ROUND_CLOSEST(
				bcdev->read_buffer_dump.data_buffer[2], 1000);
			chip->batt_volt_min = (int)bcdev->read_buffer_dump.data_buffer[13];
		}
	}

	return 0;
}

static void oplus_check_battery_vol_diff(struct battery_chg_dev *bcdev)
{
	struct oplus_chg_chip *chip = bcdev->chip;
	int diff;

	if (chip->vbatt_num != 2 ||
	    bcdev->read_buffer_size < 14 * sizeof(u32))
		return;

	diff = abs(chip->batt_volt_max - chip->batt_volt_min);
	if (diff > 1000) {
		if (++bcdev->battery_voltage_diff_count < 6 ||
		    bcdev->battery_voltage_mismatch)
			return;

		bcdev->battery_voltage_mismatch = true;
		bcdev->battery_voltage_diff_count = 0;
		chip->authenticate = false;
		if (!smbchg_charging_disable(bcdev))
			bcdev->voltage_diff_stopped = true;
		return;
	}

	if (!bcdev->battery_voltage_mismatch)
		bcdev->battery_voltage_diff_count = 0;
	else if (++bcdev->battery_voltage_diff_count >= 6) {
		bcdev->battery_voltage_mismatch = false;
		bcdev->battery_voltage_diff_count = 0;
		chip->authenticate = true;
		if (bcdev->voltage_diff_stopped && chip->charger_exist &&
		    !chip->stop_chg && !bcdev->protection_stopped &&
		    !smbchg_charging_enable(bcdev))
			bcdev->voltage_diff_stopped = false;
	}
}

static void oplus_chg_aicl_check(struct battery_chg_dev *bcdev)
{
	if (!bcdev->aicl_pending || bcdev->voocphy_chip->fastchg_ing)
		return;

	if (!write_property_id(bcdev, &bcdev->psy_list[PSY_TYPE_USB],
			       USB_SET_RERUN_AICL, 1))
		bcdev->aicl_pending = false;
}

static void oplus_chg_protection_check(struct battery_chg_dev *bcdev)
{
	struct oplus_chg_chip *chip = bcdev->chip;
	struct psy_state *bat = &bcdev->psy_list[PSY_TYPE_BATTERY];
	bool unsafe = false;
	int rc;

	rc = read_property_id(bcdev, bat, BATT_HEALTH);
	if (!rc && bat->prop[BATT_HEALTH] != POWER_SUPPLY_HEALTH_GOOD &&
	    bat->prop[BATT_HEALTH] != POWER_SUPPLY_HEALTH_UNKNOWN)
		unsafe = true;

	rc = read_property_id(bcdev, bat, BATT_BATTERY_AUTH);
	if (!rc && !bat->prop[BATT_BATTERY_AUTH])
		unsafe = true;

	if (unsafe && !bcdev->protection_stopped) {
		rc = smbchg_charging_disable(bcdev);
		if (!rc)
			bcdev->protection_stopped = true;
	} else if (!unsafe && bcdev->protection_stopped && !chip->stop_chg) {
		rc = smbchg_charging_enable(bcdev);
		if (!rc)
			bcdev->protection_stopped = false;
	}
}

static void oplus_chg_check_tbatt_normal_status(struct battery_chg_dev *bcdev)
{
	if (!bcdev->voocphy_chip->fastchg_start &&
	    !bcdev->voocphy_chip->fastchg_ing)
		return;

	if (bcdev->match_temp_valid &&
	    bcdev->match_temp == bcdev->chip->tbatt_temp)
		return;

	if (!write_property_id(bcdev, &bcdev->psy_list[PSY_TYPE_BATTERY],
			       BATT_SET_MATCH_TEMP, bcdev->chip->tbatt_temp)) {
		bcdev->match_temp = bcdev->chip->tbatt_temp;
		bcdev->match_temp_valid = true;
	}
}

static void oplus_chg_check_status_full(struct battery_chg_dev *bcdev)
{
	struct psy_state *bat = &bcdev->psy_list[PSY_TYPE_BATTERY];

	if (!read_property_id(bcdev, bat, BATT_STATUS))
		bcdev->chip->hw_full =
			bat->prop[BATT_STATUS] == POWER_SUPPLY_STATUS_FULL;
	else
		bcdev->chip->hw_full = bcdev->chip->charger_exist &&
			bcdev->chip->soc >= 100;

	bcdev->chip->sw_full = bcdev->chip->hw_full;
}

static void oplus_chg_battery_notify_check(struct battery_chg_dev *bcdev)
{
	// power_supply_changed(bcdev->battmgr->bat_psy);
	power_supply_changed(bcdev->battmgr->usb_psy);
}

static void oplus_comm_check_fgreset(struct battery_chg_dev *bcdev)
{
	struct psy_state *bat = &bcdev->psy_list[PSY_TYPE_BATTERY];

	/* Keep authentication current; the downstream FG reset bus is not exposed. */
	if (!read_property_id(bcdev, bat, BATT_BATTERY_AUTH))
		bcdev->chip->authenticate = bat->prop[BATT_BATTERY_AUTH];
}

static void oplus_chg_pd_config(struct battery_chg_dev *bcdev)
{
	struct psy_state *usb = &bcdev->psy_list[PSY_TYPE_USB];
	int type;

	if (read_property_id(bcdev, usb, USB_ADAP_TYPE))
		return;
	type = usb->prop[USB_ADAP_TYPE];
	if (type != POWER_SUPPLY_USB_TYPE_PD &&
	    type != POWER_SUPPLY_USB_TYPE_PD_DRP &&
	    type != POWER_SUPPLY_USB_TYPE_PD_PPS &&
	    type != POWER_SUPPLY_USB_TYPE_PD_SDP)
		return;

	if (bcdev->chip->pd_volt != PDO_9V) {
		if (!write_property_id(bcdev,
				       &bcdev->psy_list[PSY_TYPE_BATTERY],
				       BATT_SET_PDO, PDO_9V))
			bcdev->chip->pd_volt = PDO_9V;
	}
}

static void oplus_chg_update_work(struct work_struct *work)
{
	struct delayed_work *dwork = to_delayed_work(work);
	struct battery_chg_dev *bcdev = container_of(dwork, struct battery_chg_dev, update_work);
	struct oplus_chg_chip *chip = bcdev->chip;
	int ret;

	ret = oplus_charger_detect_check(bcdev);
	if (ret < 0)
		dev_err(bcdev->dev, "charger detect/configuration failed: %d\n", ret);

	ret = oplus_chg_get_battery_data(bcdev);
	if (ret < 0)
		dev_err(bcdev->dev, "battery gauge update failed: %d\n", ret);
	oplus_check_battery_vol_diff(bcdev);

	if (chip->charger_exist) {
		oplus_chg_aicl_check(bcdev);
		oplus_chg_protection_check(bcdev);
		oplus_chg_check_tbatt_normal_status(bcdev);
		oplus_chg_check_status_full(bcdev);
		oplus_chg_battery_notify_check(bcdev);
		oplus_comm_check_fgreset(bcdev);
		oplus_chg_pd_config(bcdev);
	} else {
		bcdev->aicl_pending = false;
	}

	// power_supply_changed(bcdev->battmgr->bat_psy);
	power_supply_changed(bcdev->battmgr->usb_psy);
	mod_delayed_work(system_wq, &bcdev->update_work,
			 OPLUS_CHG_UPDATE_INTERVAL(oplus_chg_update_slow(chip)));
}

#define MAX_VBUS_CHECK_COUNTS			4
#define VOLTAGE_800MV				800
#define GET_INFO_FROMADS_MAXIMIT		3

static void oplus_plugin_irq_work(struct work_struct *work)
{
	struct delayed_work *dwork = to_delayed_work(work);
	struct battery_chg_dev *bcdev = container_of(dwork, struct battery_chg_dev, plugin_irq_work);
	struct psy_state *pst = &bcdev->psy_list[PSY_TYPE_USB];
	struct oplus_chg_chip *chip = bcdev->chip;
	struct oplus_voocphy_manager *voocphy_chip = bcdev->voocphy_chip;
	bool usb_plugin_status;
	int rc;

	if (!chip) {
		chg_err("chip is NULL!\n");
		return;
	}

	bcdev->plugin_already_run = true;

	rc = read_property_id(bcdev, pst, USB_IN_STATUS);
	if (rc < 0) {
		bcdev->usb_in_status = false;
		chg_err("read usb_in_status fail, rc=%d\n", rc);
		return;
	}
	if (pst->prop[USB_IN_STATUS] > 0) {
		bcdev->usb_in_status = 1;
	} else {
		bcdev->usb_in_status = 0;
		bcdev->pd_svooc = false;
		chip->pd_svooc = false;
	}
	usb_plugin_status = pst->prop[USB_IN_STATUS] & 0xff;

	voocphy_chip->adspvoocphy_fastchg_start = false;
	chg_err("!!!prop[%d], usb_online[%d]\n", pst->prop[USB_IN_STATUS], bcdev->usb_in_status);
	// if (oplus_voocphy_get_bidirect_cp_support()) {
	// 	chg_err("is_abnormal_adapter[%d]\n", chip->is_abnormal_adapter);
	// 	oplus_chg_check_break(usb_plugin_status);
	// 	if (!bcdev->usb_in_status) {
	// 		if (oplus_vooc_get_fastchg_started() == true) {
	// 			chg_err("!!!Air charging happen,need check charger out\n");
	// 			schedule_delayed_work(&bcdev->check_charger_out_work,
	// 						round_jiffies_relative(msecs_to_jiffies(1500)));
	// 		} else {
	// 			schedule_delayed_work(&bcdev->check_charger_out_work,
	// 						round_jiffies_relative(msecs_to_jiffies(3000)));
	// 		}
	// 	}
	// }
	bcdev->real_chg_type = POWER_SUPPLY_TYPE_UNKNOWN;

	mod_delayed_work(system_highpri_wq, &bcdev->ctrl_lcm_frequency, 50);

	if (bcdev->usb_in_status && chip->charger_type == POWER_SUPPLY_TYPE_WIRELESS)
		chip->charger_type = POWER_SUPPLY_TYPE_UNKNOWN;
	else if (!bcdev->usb_in_status && chip->charger_volt < 3500) {
		bcdev->pd_svooc = false;
		chip->pd_svooc = false;
	}

	chg_err("!!!usb_pre_plugin_status[%d], usb_plugin_status[%d]\n",
		bcdev->prev_usb_in_status, usb_plugin_status);
	if (bcdev->prev_usb_in_status != usb_plugin_status || !usb_plugin_status) {
		if (usb_plugin_status) {
			chip->charger_type = POWER_SUPPLY_TYPE_UNKNOWN;
			chip->real_charger_type = POWER_SUPPLY_TYPE_UNKNOWN;
		}
		mod_delayed_work(system_wq, &bcdev->update_work, 0);
	}
	bcdev->prev_usb_in_status = usb_plugin_status;

	if (bcdev->usb_in_status  == 1) {
		if (chip->usbtemp_wq_init_finished)
			chip->usbtemp_check = true;
	} else {
		chip->usbtemp_check = false;
		if (voocphy_chip->voocphy_bidirect_cp_support)
			mod_delayed_work(system_wq,
					 &bcdev->adsp_voocphy_check_charger_out_work,
					 msecs_to_jiffies(voocphy_chip->fastchg_ing ?
							 1500 : 3000));
		bcdev->pd_svooc = false;
		chip->pd_svooc = false;
		bcdev->hvdcp_detach_time = div_u64(ktime_get_boottime_ns(), NSEC_PER_MSEC);
		if (bcdev->hvdcp_detect_ok &&
		    bcdev->hvdcp_detach_time >= bcdev->hvdcp_detect_time &&
		    bcdev->hvdcp_detach_time - bcdev->hvdcp_detect_time <=
							OPLUS_HVDCP_DETECT_TO_DETACH_TIME) {
			bcdev->hvdcp_disable = true;
			mod_delayed_work(system_wq, &bcdev->hvdcp_disable_work,
					 OPLUS_HVDCP_DISABLE_INTERVAL);
		} else {
			bcdev->hvdcp_detect_ok = false;
			bcdev->hvdcp_detect_time = 0;
			bcdev->hvdcp_disable = false;
		}
		bcdev->adsp_voocphy_err_check = false;
		bcdev->pd_type_checked = false;
		cancel_delayed_work(&bcdev->adsp_voocphy_err_work);
		cancel_delayed_work(&bcdev->adsp_voocphy_check_charger_out_work);
		chip->charger_type = POWER_SUPPLY_TYPE_UNKNOWN;
		chip->real_charger_type = POWER_SUPPLY_TYPE_UNKNOWN;
		chip->charger_exist = false;
	}
	power_supply_changed(bcdev->battmgr->usb_psy);
	printk(KERN_ERR "!!!pd_svooc[%d]\n", bcdev->pd_svooc);
}

static const int battery_prop_map[] = {
	[POWER_SUPPLY_PROP_STATUS]			= BATT_STATUS,
	[POWER_SUPPLY_PROP_HEALTH]			= BATT_HEALTH,
	[POWER_SUPPLY_PROP_PRESENT]			= BATT_PRESENT,
	[POWER_SUPPLY_PROP_CHARGE_TYPE]			= BATT_CHG_TYPE,
	[POWER_SUPPLY_PROP_CAPACITY]			= BATT_CAPACITY,
	[POWER_SUPPLY_PROP_VOLTAGE_OCV]			= BATT_VOLT_OCV,
	[POWER_SUPPLY_PROP_VOLTAGE_NOW]			= BATT_VOLT_NOW,
	[POWER_SUPPLY_PROP_VOLTAGE_MAX]			= BATT_VOLT_MAX,
	[POWER_SUPPLY_PROP_CURRENT_NOW]			= BATT_CURR_NOW,
	[POWER_SUPPLY_PROP_CHARGE_CONTROL_LIMIT]	= BATT_CHG_CTRL_LIM,
	[POWER_SUPPLY_PROP_CHARGE_CONTROL_LIMIT_MAX]	= BATT_CHG_CTRL_LIM_MAX,
	[POWER_SUPPLY_PROP_TEMP]			= BATT_TEMP,
	[POWER_SUPPLY_PROP_TECHNOLOGY]			= BATT_TECHNOLOGY,
	[POWER_SUPPLY_PROP_CHARGE_COUNTER]		= BATT_CHG_COUNTER,
	[POWER_SUPPLY_PROP_CYCLE_COUNT]			= BATT_CYCLE_COUNT,
	[POWER_SUPPLY_PROP_CHARGE_FULL_DESIGN]		= BATT_CHG_FULL_DESIGN,
	[POWER_SUPPLY_PROP_CHARGE_FULL]			= BATT_CHG_FULL,
	[POWER_SUPPLY_PROP_MODEL_NAME]			= BATT_MODEL_NAME,
	[POWER_SUPPLY_PROP_TIME_TO_FULL_AVG]		= BATT_TTF_AVG,
	[POWER_SUPPLY_PROP_TIME_TO_EMPTY_AVG]		= BATT_TTE_AVG,
	[POWER_SUPPLY_PROP_POWER_NOW]			= BATT_POWER_NOW,
	[POWER_SUPPLY_PROP_POWER_AVG]			= BATT_POWER_AVG,
	[POWER_SUPPLY_PROP_VOLTAGE_MIN]			= BATT_VOLT_MIN,
	[POWER_SUPPLY_PROP_CAPACITY_LEVEL]		= BATT_CAPACITY,
};

static int __battery_psy_set_charge_current(struct battery_chg_dev *bcdev,
					u32 fcc_ua)
{
	int rc;

	if (bcdev->restrict_chg_en) {
		fcc_ua = min_t(u32, fcc_ua, bcdev->restrict_fcc_ua);
		fcc_ua = min_t(u32, fcc_ua, bcdev->thermal_fcc_ua);
	}

	rc = write_property_id(bcdev, &bcdev->psy_list[PSY_TYPE_BATTERY],
				BATT_CHG_CTRL_LIM, fcc_ua);
	if (rc < 0)
		chg_err("Failed to set FCC %u, rc=%d\n", fcc_ua, rc);
	else
		pr_debug("Set FCC to %u uA\n", fcc_ua);

	return rc;
}

static int battery_psy_get_prop(struct power_supply *psy,
		enum power_supply_property prop,
		union power_supply_propval *pval)
{
	struct qcom_battmgr *battmgr = power_supply_get_drvdata(psy);
	struct battery_chg_dev *bcdev = battmgr->bcdev;
	struct oplus_chg_chip *chip = bcdev->chip;
	struct psy_state *pst = &bcdev->psy_list[PSY_TYPE_BATTERY];
	struct psy_state *pst_usb = &bcdev->psy_list[PSY_TYPE_USB];
	int prop_id, rc;

	pval->intval = -ENODATA;
	if (prop == POWER_SUPPLY_PROP_VOLTAGE_MIN) {
		pval->intval = chip->batt_volt_min * 1000;
		return 0;
	}

	prop_id = pst->map[prop];
	if (prop_id < 0)
		return prop_id;
	if (prop == POWER_SUPPLY_PROP_CHARGE_TYPE &&
	    (bcdev->voocphy_chip->fastchg_ing ||
	     bcdev->voocphy_chip->fastchg_start)) {
		pval->intval = POWER_SUPPLY_CHARGE_TYPE_FAST;
		return 0;
	}
	if (bcdev->soccp_support)
		return 0;
	else
		rc = read_property_id(bcdev, pst, prop_id);
	if (rc < 0)
		return rc;

	switch (prop) {
	case POWER_SUPPLY_PROP_MODEL_NAME:
		pval->strval = pst->model;
		break;
	case POWER_SUPPLY_PROP_CAPACITY:
		if (bcdev->read_buffer_dump.data_buffer[3]) {
			chip->soc = DIV_ROUND_CLOSEST(bcdev->read_buffer_dump.data_buffer[3], 100);
			pval->intval = chip->soc;
		} else {
			chip->soc = DIV_ROUND_CLOSEST(pst->prop[prop_id], 100);
			pval->intval = chip->soc;
		}
		break;
	case POWER_SUPPLY_PROP_CAPACITY_LEVEL:
		pval->intval = POWER_SUPPLY_CAPACITY_LEVEL_NORMAL;
		if (bcdev->read_buffer_dump.data_buffer[3])
			chip->soc = DIV_ROUND_CLOSEST(
				bcdev->read_buffer_dump.data_buffer[3], 100);
		else
			chip->soc = DIV_ROUND_CLOSEST(pst->prop[BATT_CAPACITY], 100);
		if (chip->soc <= 0)
			pval->intval = POWER_SUPPLY_CAPACITY_LEVEL_CRITICAL;
		else if (chip->soc <= 5)
			pval->intval = POWER_SUPPLY_CAPACITY_LEVEL_LOW;
		else if (chip->soc >= 100)
			pval->intval = POWER_SUPPLY_CAPACITY_LEVEL_FULL;
		break;
	case POWER_SUPPLY_PROP_TEMP:
		chip->tbatt_temp = bcdev->read_buffer_dump.data_buffer[0] ?
			bcdev->read_buffer_dump.data_buffer[0] :
			DIV_ROUND_CLOSEST(pst->prop[prop_id], 10);
		pval->intval = chip->tbatt_temp;
		break;
	case POWER_SUPPLY_PROP_STATUS:
		rc = read_property_id(bcdev, pst_usb, USB_ONLINE);
		if (rc < 0)
			return rc;

		if (pst_usb->prop[USB_ONLINE] && chip->soc >= 100)
			pval->intval = POWER_SUPPLY_STATUS_FULL;
		else if (pst_usb->prop[USB_ONLINE] &&
			 !fg_bq27541_get_battery_authenticate(bcdev))
			pval->intval = POWER_SUPPLY_STATUS_NOT_CHARGING;
		else if (pst_usb->prop[USB_ONLINE])
			pval->intval = POWER_SUPPLY_STATUS_CHARGING;
		else
			pval->intval = POWER_SUPPLY_STATUS_DISCHARGING;
		break;
	case POWER_SUPPLY_PROP_CHARGE_TYPE:
		if (bcdev->voocphy_chip->fastchg_to_warm)
			pval->intval = POWER_SUPPLY_CHARGE_TYPE_TRICKLE;
		else
			pval->intval = pst->prop[prop_id];
		break;
	// case POWER_SUPPLY_PROP_CHARGE_CONTROL_LIMIT:
	// 	pval->intval = bcdev->curr_thermal_level;
	// 	break;
	// case POWER_SUPPLY_PROP_CHARGE_CONTROL_LIMIT_MAX:
	// 	pval->intval = bcdev->num_thermal_levels;
	// 	break;
	case POWER_SUPPLY_PROP_CURRENT_NOW:
		if (!bcdev->usb_in_status)
			chip->icharging = (int)bcdev->read_buffer_dump.data_buffer[1];
		else
			chip->icharging = (int)pst->prop[prop_id];
		pval->intval = -chip->icharging;
		break;
	case POWER_SUPPLY_PROP_VOLTAGE_NOW:
		if ((int)bcdev->read_buffer_dump.data_buffer[2])
			pval->intval = (int)bcdev->read_buffer_dump.data_buffer[2];
		else
			pval->intval = pst->prop[prop_id];
		break;
	case POWER_SUPPLY_PROP_CYCLE_COUNT:
		if ((int)bcdev->read_buffer_dump.data_buffer[5])
			pval->intval = (int)bcdev->read_buffer_dump.data_buffer[5];
		else
			pval->intval = pst->prop[prop_id];
		break;
	default:
		pval->intval = pst->prop[prop_id];
	 	break;
	}

	return rc;
}

static int battery_psy_set_prop(struct power_supply *psy,
		enum power_supply_property prop,
		const union power_supply_propval *pval)
{
	struct qcom_battmgr *battmgr = power_supply_get_drvdata(psy);

	switch (prop) {
	case POWER_SUPPLY_PROP_CHARGE_CONTROL_LIMIT:
		if (pval->intval < 0)
			return -EINVAL;
		return __battery_psy_set_charge_current(battmgr->bcdev,
							 pval->intval);
	default:
		return -EINVAL;
	}

	return 0;
}

static int battery_psy_prop_is_writeable(struct power_supply *psy,
		enum power_supply_property prop)
{
	switch (prop) {
	case POWER_SUPPLY_PROP_CHARGE_CONTROL_LIMIT:
		return 1;
	default:
		break;
	}

	return 0;
}

static enum power_supply_property battery_props[] = {
	POWER_SUPPLY_PROP_STATUS,
	POWER_SUPPLY_PROP_HEALTH,
	POWER_SUPPLY_PROP_PRESENT,
	POWER_SUPPLY_PROP_CHARGE_TYPE,
	POWER_SUPPLY_PROP_CAPACITY,
	POWER_SUPPLY_PROP_VOLTAGE_OCV,
	POWER_SUPPLY_PROP_VOLTAGE_NOW,
	POWER_SUPPLY_PROP_VOLTAGE_MAX,
	POWER_SUPPLY_PROP_CURRENT_NOW,
	POWER_SUPPLY_PROP_CHARGE_CONTROL_LIMIT,
	POWER_SUPPLY_PROP_CHARGE_CONTROL_LIMIT_MAX,
	POWER_SUPPLY_PROP_TEMP,
	POWER_SUPPLY_PROP_TECHNOLOGY,
	POWER_SUPPLY_PROP_CHARGE_COUNTER,
	POWER_SUPPLY_PROP_CYCLE_COUNT,
	POWER_SUPPLY_PROP_CHARGE_FULL_DESIGN,
	POWER_SUPPLY_PROP_CHARGE_FULL,
	POWER_SUPPLY_PROP_MODEL_NAME,
	POWER_SUPPLY_PROP_TIME_TO_FULL_AVG,
	POWER_SUPPLY_PROP_TIME_TO_EMPTY_AVG,
	POWER_SUPPLY_PROP_POWER_NOW,
	POWER_SUPPLY_PROP_POWER_AVG,
	POWER_SUPPLY_PROP_VOLTAGE_MIN,
	POWER_SUPPLY_PROP_CAPACITY_LEVEL,
};

static const struct power_supply_desc batt_psy_desc = {
	.name			= "battery",
	.type			= POWER_SUPPLY_TYPE_BATTERY,
	.properties		= battery_props,
	.num_properties		= ARRAY_SIZE(battery_props),
	.get_property		= battery_psy_get_prop,
	.set_property		= battery_psy_set_prop,
	.property_is_writeable	= battery_psy_prop_is_writeable,
};


static const int usb_prop_map[] = {
	[POWER_SUPPLY_PROP_ONLINE] = USB_ONLINE,
	[POWER_SUPPLY_PROP_VOLTAGE_NOW] = USB_VOLT_NOW,
	[POWER_SUPPLY_PROP_VOLTAGE_MAX] = USB_VOLT_MAX,
	[POWER_SUPPLY_PROP_CURRENT_NOW] = USB_CURR_NOW,
	[POWER_SUPPLY_PROP_CURRENT_MAX] = USB_CURR_MAX,
	[POWER_SUPPLY_PROP_INPUT_CURRENT_LIMIT] = USB_INPUT_CURR_LIMIT,
	[POWER_SUPPLY_PROP_USB_TYPE] = USB_ADAP_TYPE,
	[POWER_SUPPLY_PROP_TEMP] = USB_TEMP,
};

static int usb_psy_get_prop(struct power_supply *psy,
		enum power_supply_property prop,
		union power_supply_propval *pval)
{
	struct qcom_battmgr *battmgr = power_supply_get_drvdata(psy);
	struct battery_chg_dev *bcdev = battmgr->bcdev;
	struct psy_state *pst = &bcdev->psy_list[PSY_TYPE_USB];
	int prop_id, rc;

	pval->intval = -ENODATA;

	// prop_id = get_property_id(pst, prop);
	prop_id = pst->map[prop];
	if (prop_id < 0)
		return prop_id;

	if (bcdev->soccp_support)
		return 0;
	else
		rc = read_property_id(bcdev, pst, prop_id);
	if (rc < 0)
		return rc;

	if (prop_id == USB_ONLINE) {
		mod_delayed_work(system_wq, &bcdev->update_work, 0);
		bcdev->usb_in_status = pst->prop[prop_id];
	}

	if (prop == POWER_SUPPLY_PROP_ONLINE && bcdev->otg_online)
		pval->intval = 1;
	else
		pval->intval = pst->prop[prop_id];

	return 0;
}

static enum power_supply_property usb_props[] = {
	POWER_SUPPLY_PROP_ONLINE,
	POWER_SUPPLY_PROP_VOLTAGE_NOW,
	POWER_SUPPLY_PROP_VOLTAGE_MAX,
	POWER_SUPPLY_PROP_CURRENT_NOW,
	POWER_SUPPLY_PROP_CURRENT_MAX,
	POWER_SUPPLY_PROP_INPUT_CURRENT_LIMIT,
	POWER_SUPPLY_PROP_USB_TYPE,
	POWER_SUPPLY_PROP_TEMP,
};

static struct power_supply_desc usb_psy_desc = {
	.name			= "usb",
	.type			= POWER_SUPPLY_TYPE_USB,
	.properties		= usb_props,
	.num_properties		= ARRAY_SIZE(usb_props),
	.get_property		= usb_psy_get_prop,
	.usb_types		= BIT(POWER_SUPPLY_USB_TYPE_UNKNOWN) |
				  BIT(POWER_SUPPLY_USB_TYPE_SDP)     |
				  BIT(POWER_SUPPLY_USB_TYPE_DCP)     |
				  BIT(POWER_SUPPLY_USB_TYPE_CDP)     |
				  BIT(POWER_SUPPLY_USB_TYPE_ACA)     |
				  BIT(POWER_SUPPLY_USB_TYPE_C)       |
				  BIT(POWER_SUPPLY_USB_TYPE_PD)      |
				  BIT(POWER_SUPPLY_USB_TYPE_PD_DRP)  |
				  BIT(POWER_SUPPLY_USB_TYPE_PD_PPS)  |
				  BIT(POWER_SUPPLY_USB_TYPE_APPLE_BRICK_ID),
};

static const int sm8350_wls_prop_map[] = {
	[POWER_SUPPLY_PROP_ONLINE] = WLS_ONLINE,
	[POWER_SUPPLY_PROP_VOLTAGE_NOW]	= WLS_VOLT_NOW,
	[POWER_SUPPLY_PROP_VOLTAGE_MAX]	= WLS_VOLT_MAX,
	[POWER_SUPPLY_PROP_CURRENT_NOW]	= WLS_CURR_NOW,
	[POWER_SUPPLY_PROP_CURRENT_MAX] = WLS_CURR_MAX,
	[POWER_SUPPLY_PROP_PRESENT] = WLS_ONLINE,
};

static int wls_psy_get_prop(struct power_supply *psy,
		enum power_supply_property prop,
		union power_supply_propval *pval)
{
	struct qcom_battmgr *battmgr = power_supply_get_drvdata(psy);
	struct battery_chg_dev *bcdev = battmgr->bcdev;
	struct psy_state *pst = &bcdev->psy_list[PSY_TYPE_WLS];
	int prop_id, rc;

	pval->intval = -ENODATA;

	// prop_id = get_property_id(pst, prop);
	prop_id = pst->map[prop];
	if (prop_id < 0)
		return prop_id;

	rc = read_property_id(bcdev, pst, prop_id);
	if (rc < 0)
		return rc;

	pval->intval = pst->prop[prop_id];

	return 0;
}

static enum power_supply_property sm8350_wls_props[] = {
	POWER_SUPPLY_PROP_ONLINE,
	POWER_SUPPLY_PROP_VOLTAGE_NOW,
	POWER_SUPPLY_PROP_VOLTAGE_MAX,
	POWER_SUPPLY_PROP_CURRENT_NOW,
	POWER_SUPPLY_PROP_CURRENT_MAX,
	POWER_SUPPLY_PROP_PRESENT,
};

static const struct power_supply_desc sm8350_wls_psy_desc = {
	.name			= "wireless",
	.type			= POWER_SUPPLY_TYPE_WIRELESS,
	.properties		= sm8350_wls_props,
	.num_properties		= ARRAY_SIZE(sm8350_wls_props),
	.get_property		= wls_psy_get_prop,
};

static const int sm8550_wls_prop_map[] = {
	[POWER_SUPPLY_PROP_ONLINE]		= WLS_ONLINE,
	[POWER_SUPPLY_PROP_VOLTAGE_NOW]		= WLS_VOLT_NOW,
	[POWER_SUPPLY_PROP_VOLTAGE_MAX]		= WLS_VOLT_MAX,
	[POWER_SUPPLY_PROP_CURRENT_NOW]		= WLS_CURR_NOW,
	[POWER_SUPPLY_PROP_CURRENT_MAX]		= WLS_CURR_MAX,
	[POWER_SUPPLY_PROP_INPUT_CURRENT_LIMIT]	= WLS_INPUT_CURR_LIMIT,
	[POWER_SUPPLY_PROP_TEMP]		= WLS_CONN_TEMP,
	[POWER_SUPPLY_PROP_PRESENT]		= WLS_ONLINE,
};

static enum power_supply_property sm8550_wls_props[] = {
	POWER_SUPPLY_PROP_ONLINE,
	POWER_SUPPLY_PROP_VOLTAGE_NOW,
	POWER_SUPPLY_PROP_VOLTAGE_MAX,
	POWER_SUPPLY_PROP_CURRENT_NOW,
	POWER_SUPPLY_PROP_CURRENT_MAX,
	POWER_SUPPLY_PROP_INPUT_CURRENT_LIMIT,
	POWER_SUPPLY_PROP_TEMP,
	POWER_SUPPLY_PROP_PRESENT,
};

static const struct power_supply_desc sm8550_wls_psy_desc = {
	.name			= "wireless",
	.type			= POWER_SUPPLY_TYPE_WIRELESS,
	.properties		= sm8550_wls_props,
	.num_properties		= ARRAY_SIZE(sm8550_wls_props),
	.get_property		= wls_psy_get_prop,
};

static void handle_notification(struct qcom_battmgr *battmgr, const struct qcom_battmgr_message *msg,
				int len)
{
	struct battery_chg_dev *bcdev = battmgr->bcdev;
	int chg_type;
	unsigned int notification;
	struct psy_state *pst = NULL;


	if (len != sizeof(struct pmic_glink_hdr) + sizeof(msg->notification)) {
		dev_warn(battmgr->dev, "Incorrect response length %d\n", len);
		return;
	}

	notification = le32_to_cpu(msg->notification);
	notification &= 0xff;
	switch (notification) {
	case BC_BATTERY_STATUS_GET:
	case BC_GENERIC_NOTIFY:
		pst = &bcdev->psy_list[PSY_TYPE_BATTERY];
		break;
	case BC_USB_STATUS_GET:
		pst = &bcdev->psy_list[PSY_TYPE_USB];
		mod_delayed_work(system_wq, &bcdev->update_work, 0);
		break;
	case BC_WLS_STATUS_GET:
		pst = &bcdev->psy_list[PSY_TYPE_WLS];
		break;
	case BC_PD_SVOOC:
		pst = &bcdev->psy_list[PSY_TYPE_USB];
		printk(KERN_ERR "!!!:%s, should set pd_svooc\n", __func__);
		bcdev->pd_svooc = true;
		bcdev->chip->pd_svooc = true;
		mod_delayed_work(system_wq, &bcdev->update_work, 0);
		printk(KERN_ERR "!!!:%s, pd_svooc[%d]\n", __func__, bcdev->pd_svooc);
		break;
	case BC_ABNORMAL_PD_SVOOC_ADAPTER:
		printk(KERN_ERR "!!!:%s, is_abnormal_adapter\n", __func__);
		bcdev->chip->is_abnormal_adapter = true;
		break;
	case BC_VOOC_STATUS_GET:
		mod_delayed_work(system_wq, &bcdev->adsp_voocphy_status_work, 0);
		break;
	case BC_OTG_ENABLE:
		printk(KERN_ERR "!!!!!enable otg\n");
		pst = &bcdev->psy_list[PSY_TYPE_USB];
		bcdev->otg_online = true;
		bcdev->pd_svooc = false;
		bcdev->chip->pd_svooc = false;
		mod_delayed_work(system_wq, &bcdev->update_work, 0);
		// schedule_delayed_work(&bcdev->otg_vbus_enable_work, 0);
		break;
	case BC_OTG_DISABLE:
		printk(KERN_ERR "!!!!!disable otg\n");
		pst = &bcdev->psy_list[PSY_TYPE_USB];
		bcdev->otg_online = false;
		mod_delayed_work(system_wq, &bcdev->update_work, 0);
		// schedule_delayed_work(&bcdev->otg_vbus_enable_work, 0);
		break;
	case BC_ADSP_NOTIFY_TRACK:
		pr_info("!!!!!adsp track notify\n");
		// schedule_delayed_work(&bcdev->adsp_track_notify_work, 0);
		break;
	case BC_VOOC_VBUS_ADC_ENABLE:
		printk(KERN_ERR "!!!!!vooc_vbus_adc_enable\n");
		bcdev->adsp_voocphy_err_check = true;
		bcdev->voocphy_chip->fastchg_start = true;
		mod_delayed_work(system_wq, &bcdev->adsp_voocphy_err_work,
				 msecs_to_jiffies(8500));
		// if (is_ext_chg_ops()) {
		// 	oplus_chg_disable_charge();
		// 	oplus_chg_suspend_charger();/*excute in glink loop for real time*/
		// } else {
		// 	schedule_delayed_work(&bcdev->vbus_adc_enable_work, 0);/*excute in work to avoid glink dead loop*/
		// }
		break;
	case BC_CID_DETECT:
		printk(KERN_ERR "!!!!!cid detect || no detect\n");
		mod_delayed_work(system_wq, &bcdev->cid_status_change_work, 0);
		break;
	case BC_QC_DETECT:
		chg_type = opchg_get_charger_type(bcdev);
		bcdev->chip->charger_type = chg_type;
		bcdev->chip->real_charger_type = chg_type;
		bcdev->real_chg_type = chg_type;
		bcdev->hvdcp_detect_ok = true;
		bcdev->hvdcp_detect_time = div_u64(ktime_get_boottime_ns(),
							  NSEC_PER_MSEC);
		break;
	case BC_TYPEC_STATE_CHANGE:
		printk(KERN_ERR "!!!!!typec_state_change_work\n");
		pst = &bcdev->psy_list[PSY_TYPE_USB];
		mod_delayed_work(system_wq, &bcdev->typec_state_change_work, 0);
		break;
	case BC_PLUGIN_IRQ:
		printk(KERN_ERR "!!!!!oplus_plugin_irq_work\n");
		schedule_delayed_work(&bcdev->plugin_irq_work, 0);
		break;
	case BC_APSD_DONE:
		printk(KERN_ERR "!!!!!oplus_apsd_done_work\n");
		bcdev->aicl_pending = true;
		mod_delayed_work(system_wq, &bcdev->update_work, 0);
		break;
	case BC_CHG_STATUS_GET:
		mod_delayed_work(system_wq, &bcdev->chg_status_send_work, 0);
		break;
	case BC_ADSP_NOTIFY_AP_SUSPEND_CHG:
		printk(KERN_ERR "!!!!!oplus_apsd_notify_ap_suspend_chg\n");
		bcdev->adsp_notify_ap_suspend = true;
		break;
	case BC_UFCS_TEST_MODE_TRUE:
		bcdev->ufcs_test_mode = true;
		break;
	case BC_UFCS_TEST_MODE_FALSE:
		bcdev->ufcs_test_mode = false;
		break;
	case BC_UFCS_POWER_READY:
		bcdev->ufcs_power_ready = true;
		break;
	case BC_UFCS_HANDSHAKE_OK:
		bcdev->ufcs_handshake_ok = true;
		break;
	case BC_UFCS_DISABLE_MOS:
		bcdev->ufcs_exiting = true;
		break;
	case BC_UFCS_PDO_READY:
		bcdev->ufcs_pdo_ready = true;
		break;
	case BC_UFCS_VERIFY_AUTH_READY:
		bcdev->ufcs_verify_auth_ready = true;
		break;
	case BC_UFCS_VDM_EMARK_READY:
		bcdev->ufcs_vdm_emark_ready = true;
		break;
	case BC_UFCS_PWR_INFO_READY:
		bcdev->ufcs_power_info_ready = true;
		break;
	case BC_BATTERY_RESET_START:
		bcdev->adspfg_i2c_reset_processing = true;
		bcdev->adspfg_i2c_reset_notify_done = false;
		break;
	case HMAC_UPDATE:
		bcdev->chip->hmac = true;
		pst = &bcdev->psy_list[PSY_TYPE_BATTERY];
		break;
	case GAUGE_INITED:
		bcdev->chip->fg_soft_reset_done = true;
		pst = &bcdev->psy_list[PSY_TYPE_BATTERY];
		break;
	case UFCS_EXIT_MODE_NOTIFY:
		bcdev->ufcs_exiting = true;
		mod_delayed_work(system_wq, &bcdev->update_work, 0);
		break;
	case BC_POWER_ROLE_STATUS:
		pst = &bcdev->psy_list[PSY_TYPE_USB];
		mod_delayed_work(system_wq, &bcdev->update_work, 0);
		break;
	case BC_PD_SOFT_RESET:
		printk(KERN_ERR "!!!!!PD hard reset happend\n");
		bcdev->pd_svooc = false;
		bcdev->chip->pd_svooc = false;
		mod_delayed_work(system_wq, &bcdev->update_work, 0);
		break;
	case PD_SOURCECAP_DONE:
		bcdev->aicl_pending = true;
		mod_delayed_work(system_wq, &bcdev->update_work, 0);
		break;
	case BC_CHG_STATUS_SET:
		bcdev->adsp_notify_ap_suspend = false;
		mod_delayed_work(system_wq, &bcdev->unsuspend_usb_work, 0);
		break;
	case BC_ADSP_NOTIFY_AP_CP_BYPASS_INIT:
		printk(KERN_ERR "!!!!!BC_ADSP_NOTIFY_AP_CP_BYPASS_INIT\n");
		bcdev->cp_bypass_initialized = true;
		break;
	case BC_ADSP_NOTIFY_AP_CP_MOS_ENABLE:
		printk(KERN_ERR "!!!!!BC_ADSP_NOTIFY_AP_CP_MOS_ENABLE\n");
		bcdev->cp_mos_enabled = true;
		break;
	case BC_ADSP_NOTIFY_AP_CP_MOS_DISABLE:
		printk(KERN_ERR "!!!!!BC_ADSP_NOTIFY_AP_CP_MOS_DISABLE\n");
		bcdev->cp_mos_enabled = false;
		break;
	case BC_PPS_OPLUS:
		printk(KERN_ERR "!!!!!BC_PPS_OPLUS\n");
		mod_delayed_work(system_wq, &bcdev->update_work, 0);
		break;
	default:
		break;
	}

	if (pst && pst->psy) {
		/*
		 * For charger mode, keep the device awake at least for 50 ms
		 * so that device won't enter suspend when a non-SDP charger
		 * is removed. This would allow the userspace process like
		 * "charger" to be able to read power supply uevents to take
		 * appropriate actions (e.g. shutting down when the charger is
		 * unplugged).
		 */
		power_supply_changed(pst->psy);
		pm_wakeup_dev_event(bcdev->dev, 50, true);
	}
}

static bool validate_message(struct battery_chg_dev *bcdev, const struct battery_charger_resp_msg *resp_msg,
				size_t len)
{
	if (len != sizeof(*resp_msg)) {
		pr_err("Incorrect response length %zu for opcode %#x\n", len,
			resp_msg->hdr.opcode);
		bcdev->battmgr->error = -EINVAL;
		return false;
	}

	if (resp_msg->ret_code) {
		pr_err("Error in response for opcode %#x prop_id %u, rc=%d\n",
			resp_msg->hdr.opcode, resp_msg->property_id,
			(int)resp_msg->ret_code);
		bcdev->battmgr->error = -EREMOTEIO;
		return false;
	}

	return true;
}

static void handle_message(struct battery_chg_dev *bcdev, const void *data,
				size_t len)
{
	const struct battery_charger_resp_msg *resp_msg = data;
	const struct battery_model_resp_msg *model_resp_msg = data;
	const struct wireless_fw_check_resp *fw_check_msg;
	const struct wireless_fw_push_buf_resp *fw_resp_msg;
	const struct wireless_fw_update_status *fw_update_msg;
	const struct wireless_fw_get_version_resp *fw_ver_msg;
	const struct psy_state *pst;
	bool ack_set = false;

	switch (resp_msg->hdr.opcode) {
	case BC_BATTERY_STATUS_GET:
		pst = &bcdev->psy_list[PSY_TYPE_BATTERY];

		/* Handle model response uniquely as it's a string */
		if (pst->model && len == sizeof(*model_resp_msg)) {
			memcpy(pst->model, model_resp_msg->model, MAX_STR_LEN);
			ack_set = true;
			break;
		}

		/* Other response should be of same type as they've u32 value */
		if (validate_message(bcdev, resp_msg, len) &&
		    resp_msg->property_id < pst->prop_count) {
			pst->prop[resp_msg->property_id] = resp_msg->value;
			ack_set = true;
		}

		break;
	case BC_USB_STATUS_GET:
		pst = &bcdev->psy_list[PSY_TYPE_USB];
		if (validate_message(bcdev, resp_msg, len) &&
		    resp_msg->property_id < pst->prop_count) {
			pst->prop[resp_msg->property_id] = resp_msg->value;
			ack_set = true;
		}

		break;
	case BC_WLS_STATUS_GET:
		pst = &bcdev->psy_list[PSY_TYPE_WLS];
		if (validate_message(bcdev, resp_msg, len) &&
		    resp_msg->property_id < pst->prop_count) {
			pst->prop[resp_msg->property_id] = resp_msg->value;
			ack_set = true;
		}

		break;
	case OPLUS_OPCODE_GET_REQ:
		pst = &bcdev->psy_list[PSY_TYPE_OPLUS];
		if (validate_message(bcdev, resp_msg, len) &&
		    resp_msg->property_id < pst->prop_count) {
			pst->prop[resp_msg->property_id] = resp_msg->value;
			ack_set = true;
		}
		break;
	case BC_BATTERY_STATUS_SET:
	case BC_USB_STATUS_SET:
	case BC_WLS_STATUS_SET:
	case OPLUS_OPCODE_SET_REQ:
		if (validate_message(bcdev, data, len))
			ack_set = true;

		break;
	case BC_SET_NOTIFY_REQ:
	case BC_SHUTDOWN_NOTIFY:
		/* Always ACK response for notify request */
		ack_set = true;
		break;
	case BC_WLS_FW_CHECK_UPDATE:
		if (len == sizeof(*fw_check_msg)) {
			fw_check_msg = data;
			if (fw_check_msg->ret_code == 1)
				bcdev->wls_fw_update_reqd = true;
			ack_set = true;
		} else {
			chg_err("Incorrect response length %zu for wls_fw_check_update\n",
				len);
		}
		break;
	case BC_WLS_FW_PUSH_BUF_RESP:
		if (len == sizeof(*fw_resp_msg)) {
			fw_resp_msg = data;
			if (fw_resp_msg->fw_update_status == 1)
				complete(&bcdev->fw_buf_ack);
			ack_set = true;
		} else {
			chg_err("Incorrect response length %zu for wls_fw_push_buf_resp\n",
				len);
		}
		break;
	case BC_WLS_FW_UPDATE_STATUS_RESP:
		if (len == sizeof(*fw_update_msg)) {
			fw_update_msg = data;
			if (fw_update_msg->fw_update_done == 1)
				complete(&bcdev->fw_update_ack);
			ack_set = true;
		} else {
			chg_err("Incorrect response length %zu for wls_fw_update_status_resp\n",
				len);
		}
		break;
	case BC_WLS_FW_GET_VERSION:
		if (len == sizeof(*fw_ver_msg)) {
			fw_ver_msg = data;
			bcdev->wls_fw_version = fw_ver_msg->fw_version;
			ack_set = true;
		} else {
			chg_err("Incorrect response length %zu for wls_fw_get_version\n",
				len);
		}
		break;
	default:
		chg_err("Unknown opcode: %u\n", resp_msg->hdr.opcode);
		bcdev->battmgr->error = -EOPNOTSUPP;
		break;
	}

	if (ack_set)
		bcdev->battmgr->error = 0;
	else if (!bcdev->error_prop && !bcdev->battmgr->error)
		bcdev->battmgr->error = -EINVAL;

	if (ack_set || bcdev->error_prop || bcdev->battmgr->error)
		complete(&bcdev->battmgr->ack);
}

static void battery_chg_callback(const void *data, size_t len, void *priv)
{
	const struct pmic_glink_hdr *hdr;
	struct qcom_battmgr *battmgr = priv;
	struct battery_chg_dev *bcdev;
	unsigned int opcode;

	if (len < sizeof(*hdr))
		return;

	hdr = data;
	opcode = le32_to_cpu(hdr->opcode);
	bcdev = battmgr->bcdev;

	if (!bcdev->is_chargepd_ready)
		bcdev->is_chargepd_ready = true;

	switch (opcode) {
		case BC_NOTIFY_IND:
			handle_notification(battmgr, data, len);
			break;
		case OEM_OPCODE_READ_BUFFER:
			handle_oem_read_buffer(bcdev, data, len);
			break;
		// case BCC_OPCODE_READ_BUFFER:
		// 	handle_bcc_read_buffer(bcdev, data, len);
		// 	break;
		// case TRACK_OPCODE_READ_BUFFER:
		// 	if (battmgr->bcdev->variant == OPLUS_BATTMGR_SM8450 || battmgr->bcdev->variant == OPLUS_BATTMGR_SM8550)
		// 		handle_adsp_track_read_buffer(bcdev, data, len);
		// 	else
		// 		handle_ufcs_read_buffer(bcdev, data, len);
		// 	break;
		// case PPS_OPCODE_READ_BUFFER:
		// 	handle_pps_read_buffer(bcdev, data, len);
		// 	break;
		// case AP_OPCODE_READ_BUFFER:
		// 	if (battmgr->bcdev->variant == OPLUS_BATTMGR_SM8550)
		// 		handle_oem_read_pmic_buffer(bcdev, data, len);
		// 	else
		// 		handle_ap_read_buffer(bcdev, data, len);
		// 	break;
		// case AP_OPCODE_WRITE_BUFFER:
		// 	handle_ap_write_buffer(bcdev, data, len);
		// 	break;
		// case OPLUS_OPCODE_SET_REQ:
		// case OPLUS_OPCODE_GET_REQ:
		// 	oplus_handle_message(bcdev, data, len);
		// 	break;
		// case OPLUS_OPCODE_GET_SINK_MSG:
		// 	chg_info("OPLUS_OPCODE_GET_SINK_MSG handle\n");
		// 	handle_rechg_msg_handle(bcdev, data, len);
		// 	break;
		default:
			handle_message(bcdev, data, len);
	}
}

static int battery_chg_notify_enable(struct qcom_battmgr *battmgr)
{
	struct qcom_battmgr_enable_request req = {
		.hdr.owner = cpu_to_le32(PMIC_GLINK_OWNER_BATTMGR),
		.hdr.type = cpu_to_le32(PMIC_GLINK_NOTIFY),
		.hdr.opcode = cpu_to_le32(BC_SET_NOTIFY_REQ),
	};
	int ret;

	mutex_lock(&battmgr->lock);
	ret = qcom_battmgr_request(battmgr, &req, sizeof(req));
	mutex_unlock(&battmgr->lock);
	if (ret)
		dev_err(battmgr->dev, "Failed to enable notification ret=%d\n", ret);

	return ret;
}

static void oplus_battmgr_enable_worker(struct work_struct *work)
{
	struct qcom_battmgr *battmgr = container_of(work, struct qcom_battmgr, enable_work);
	struct battery_chg_dev *bcdev = battmgr->bcdev;

	if (battery_chg_notify_enable(battmgr))
		return;
	oplus_ap_init_adsp_gague(bcdev);
	smbchg_charging_enable(bcdev);
	oplus_first_enable_adsp_voocphy(bcdev);
	oplus_adsp_voocphy_enable(bcdev, true);
	schedule_delayed_work(&bcdev->otg_init_work, round_jiffies_relative(msecs_to_jiffies(2000)));
	mod_delayed_work(system_wq, &bcdev->update_work, 0);
}

static const struct of_device_id oplus_battmgr_of_variants[] = {
	{ .compatible = "oplus,kaanapali-pmic-glink", .data = (void *)OPLUS_BATTMGR_SM8750 },
	{ .compatible = "oplus,sm8750-pmic-glink", .data = (void *)OPLUS_BATTMGR_SM8750 },
	{ .compatible = "oplus,sm8550-pmic-glink", .data = (void *)OPLUS_BATTMGR_SM8550 },
	{ .compatible = "oplus,sm8450-pmic-glink", .data = (void *)OPLUS_BATTMGR_SM8450 },
	/* Unmatched devices falls back to OPLUS_BATTMGR_SM8650 */
	{}
};

static char *oplus_battmgr_battery[] = { "battery" };

static int oplus_battmgr_probe(struct auxiliary_device *adev,
			      const struct auxiliary_device_id *id)
{
	const struct power_supply_desc *psy_desc;
	struct power_supply_config psy_cfg_supply = {};
	struct power_supply_config psy_cfg = {};
	const struct of_device_id *match;
	struct qcom_battmgr *battmgr;
	struct battery_chg_dev *bcdev;
	struct oplus_chg_chip *chip;
	struct oplus_voocphy_manager *voocphy_chip;
	struct device *dev = &adev->dev;
	int i, ret;

	battmgr = devm_kzalloc(dev, sizeof(*battmgr), GFP_KERNEL);
	if (!battmgr)
		return -ENOMEM;

	battmgr->dev = dev;

	bcdev = devm_kzalloc(dev, sizeof(*bcdev), GFP_KERNEL);
	if (!bcdev)
		return -ENOMEM;

	battmgr->bcdev = bcdev;
	bcdev->battmgr = battmgr;
	bcdev->dev = dev;
	mutex_init(&bcdev->chg_en_lock);
	init_completion(&battmgr->ack);

	match = of_match_device(oplus_battmgr_of_variants, dev->parent);
	if (match)
		bcdev->variant = (unsigned long)match->data;
	else
		bcdev->variant = OPLUS_BATTMGR_SM8650;

	if (bcdev->variant == OPLUS_BATTMGR_SM8750)
		bcdev->soccp_support = true;

	chip = devm_kzalloc(dev, sizeof(*chip), GFP_KERNEL);
	if (!chip)
		return -ENOMEM;

	bcdev->chip = chip;
	if (device_property_read_u32(dev, "qcom,vbatt_num", &chip->vbatt_num))
		chip->vbatt_num = 1;
	if (device_property_read_u32(dev, "qcom,otg_boost_src",
				     &bcdev->otg_boost_src))
		bcdev->otg_boost_src = OTG_BOOST_SOURCE_EXTERNAL;

	voocphy_chip = devm_kzalloc(dev, sizeof(*voocphy_chip), GFP_KERNEL);
	if (!voocphy_chip)
		return -ENOMEM;

	bcdev->voocphy_chip = voocphy_chip;

	psy_cfg.drv_data = battmgr;
	psy_cfg.fwnode = dev_fwnode(&adev->dev);

	psy_cfg_supply.drv_data = battmgr;
	psy_cfg_supply.fwnode = dev_fwnode(&adev->dev);
	psy_cfg_supply.supplied_to = oplus_battmgr_battery;
	psy_cfg_supply.num_supplicants = 1;

	bcdev->psy_list[PSY_TYPE_BATTERY].map = battery_prop_map;
	bcdev->psy_list[PSY_TYPE_BATTERY].prop_count = BATT_PROP_MAX;
	bcdev->psy_list[PSY_TYPE_BATTERY].opcode_get = BC_BATTERY_STATUS_GET;
	bcdev->psy_list[PSY_TYPE_BATTERY].opcode_set = BC_BATTERY_STATUS_SET;

	bcdev->psy_list[PSY_TYPE_USB].map = usb_prop_map;
	bcdev->psy_list[PSY_TYPE_USB].prop_count = USB_PROP_MAX;
	bcdev->psy_list[PSY_TYPE_USB].opcode_get = BC_USB_STATUS_GET;
	bcdev->psy_list[PSY_TYPE_USB].opcode_set = BC_USB_STATUS_SET;

	if (bcdev->variant == OPLUS_BATTMGR_SM8450)
		bcdev->psy_list[PSY_TYPE_WLS].map = sm8350_wls_prop_map;
	else
		bcdev->psy_list[PSY_TYPE_WLS].map = sm8550_wls_prop_map;
	bcdev->psy_list[PSY_TYPE_WLS].prop_count = WLS_PROP_MAX;
	bcdev->psy_list[PSY_TYPE_WLS].opcode_get = BC_WLS_STATUS_GET;
	bcdev->psy_list[PSY_TYPE_WLS].opcode_set = BC_WLS_STATUS_SET;

	bcdev->psy_list[PSY_TYPE_OPLUS].prop_count = OPLUS_PROPERTY_MAX;
	bcdev->psy_list[PSY_TYPE_OPLUS].opcode_get = OPLUS_OPCODE_GET_REQ;
	bcdev->psy_list[PSY_TYPE_OPLUS].opcode_set = OPLUS_OPCODE_SET_REQ;

	for (i = 0; i < PSY_TYPE_MAX; i++) {
		bcdev->psy_list[i].prop =
			devm_kcalloc(dev, bcdev->psy_list[i].prop_count,
					sizeof(u32), GFP_KERNEL);
		if (!bcdev->psy_list[i].prop)
			return -ENOMEM;
	}

	bcdev->psy_list[PSY_TYPE_BATTERY].model = devm_kzalloc(dev, MAX_STR_LEN, GFP_KERNEL);
	if (!bcdev->psy_list[PSY_TYPE_BATTERY].model)
		return -ENOMEM;

	init_completion(&bcdev->oem_read_ack);
	mutex_init(&battmgr->lock);

	// INIT_WORK(&bcdev->subsys_up_work, battery_chg_subsys_up_work);
	// INIT_WORK(&bcdev->usb_type_work, battery_chg_update_usb_type_work);
	// INIT_WORK(&bcdev->plc_status_update_work, oplus_chg_adsp_plc_status_update_work);
 //
	// INIT_WORK(&bcdev->gauge_cali_track_by_plug_work, oplus_plat_gauge_cali_track_by_plug_work);
	// INIT_WORK(&bcdev->gauge_cali_track_by_full_work, oplus_plat_gauge_cali_track_by_full_work);
	INIT_DELAYED_WORK(&bcdev->adsp_voocphy_status_work,
			  oplus_adsp_voocphy_status_work);
	INIT_DELAYED_WORK(&bcdev->adsp_voocphy_check_charger_out_work,
			  oplus_adsp_voocphy_check_charger_out_work);
	INIT_DELAYED_WORK(&bcdev->adsp_voocphy_err_work,
			  oplus_adsp_voocphy_err_work);
	INIT_DELAYED_WORK(&bcdev->unsuspend_usb_work,
			  oplus_unsuspend_usb_work);
	INIT_DELAYED_WORK(&bcdev->chg_status_send_work,
			  oplus_chg_status_send_work);
	INIT_DELAYED_WORK(&bcdev->cid_status_change_work,
			  oplus_cid_status_change_work);
	INIT_DELAYED_WORK(&bcdev->typec_state_change_work,
			  oplus_typec_state_change_work);
	INIT_DELAYED_WORK(&bcdev->otg_init_work, oplus_otg_init_status_func);
	// INIT_DELAYED_WORK(&bcdev->cid_status_change_work, oplus_cid_status_change_work);
	// INIT_DELAYED_WORK(&bcdev->adsp_crash_recover_work, oplus_adsp_crash_recover_func);
	// INIT_DELAYED_WORK(&bcdev->crash_track_work, oplus_crash_track_work);
	// INIT_DELAYED_WORK(&bcdev->voocphy_enable_check_work, oplus_voocphy_enable_check_func);
	// INIT_DELAYED_WORK(&bcdev->otg_vbus_enable_work, otg_notification_handler);
	// INIT_DELAYED_WORK(&bcdev->hvdcp_disable_work, oplus_hvdcp_disable_work);
	// INIT_DELAYED_WORK(&bcdev->pd_only_check_work, oplus_pd_only_check_work);
	// INIT_DELAYED_WORK(&bcdev->otg_status_check_work, oplus_otg_status_check_work);
	// INIT_DELAYED_WORK(&bcdev->vbus_adc_enable_work, oplus_vbus_enable_adc_work);
	// INIT_DELAYED_WORK(&bcdev->oem_lcm_en_check_work, oplus_oem_lcm_en_check_work);
	// INIT_DELAYED_WORK(&bcdev->voocphy_err_work, oplus_voocphy_err_work);
	// INIT_DELAYED_WORK(&bcdev->pd_type_check_work, oplus_pd_type_check_work);
	INIT_DELAYED_WORK(&bcdev->ctrl_lcm_frequency, lcm_frequency_ctrl);
	INIT_DELAYED_WORK(&bcdev->plugin_irq_work, oplus_plugin_irq_work);
	INIT_DELAYED_WORK(&bcdev->hvdcp_disable_work, oplus_hvdcp_disable_work);
	// INIT_DELAYED_WORK(&bcdev->recheck_input_current_work, oplus_recheck_input_current_work);
	// INIT_DELAYED_WORK(&bcdev->vbus_collapse_rerun_icl_work, oplus_vbus_collapse_rerun_icl_work);
	// INIT_DELAYED_WORK(&bcdev->check_adspfg_status, oplus_check_adspfg_status_work);
	// INIT_DELAYED_WORK(&bcdev->publish_close_cp_item_work, oplus_publish_close_cp_item_work);
	// INIT_DELAYED_WORK(&bcdev->hboost_notify_work, oplus_hboost_notify_work);
	// INIT_DELAYED_WORK(&bcdev->sourcecap_done_work, oplus_sourcecap_done_work);
	// INIT_DELAYED_WORK(&bcdev->pdo_update_work, oplus_pdo_update_work);
	// INIT_DELAYED_WORK(&bcdev->sourcecap_suspend_recovery_work, oplus_sourcecap_suspend_recovery_work);
	// INIT_DELAYED_WORK(&bcdev->update_pd_svooc_work, oplus_update_pd_svooc_work);
	// INIT_DELAYED_WORK(&bcdev->iterm_timeout_work, oplus_iterm_timeout_work);
	// INIT_DELAYED_WORK(&bcdev->request_qos_work, oplus_request_qos_work);
	// INIT_DELAYED_WORK(&bcdev->release_qos_work, oplus_release_qos_work);
	// INIT_WORK(&bcdev->wired_otg_enable_work, oplus_wired_otg_enable_work);
	// INIT_DELAYED_WORK(&bcdev->ufcs_reset_work, oplus_ufcs_reset_work);
	// INIT_DELAYED_WORK(&bcdev->gauge_register_work, oplus_gauge_register_work);
	// INIT_DELAYED_WORK(&bcdev->update_common_charge_flag_work, oplus_update_common_charge_flag_work);
	// INIT_DELAYED_WORK(&bcdev->check_abnormal_usbin_status_work, oplus_check_abnormal_usbin_status_work);
	// INIT_DELAYED_WORK(&bcdev->source_pdo_check_work, oplus_source_pdo_check_work);

	INIT_DELAYED_WORK(&bcdev->update_work, oplus_chg_update_work);

	chip->charger_type = POWER_SUPPLY_TYPE_UNKNOWN;

	// ret = qcom_battmgr_charge_control_thresholds_init(battmgr);
	// if (ret < 0)
	// 	return dev_err_probe(dev, ret,
	// 			     "failed to init battery charge control thresholds\n");

	battmgr->bat_psy = devm_power_supply_register(dev, &batt_psy_desc, &psy_cfg);
	if (IS_ERR(battmgr->bat_psy))
		return dev_err_probe(dev, PTR_ERR(battmgr->bat_psy),
				     "failed to register battery power supply\n");
	bcdev->psy_list[PSY_TYPE_BATTERY].psy = battmgr->bat_psy;

	battmgr->usb_psy = devm_power_supply_register(dev, &usb_psy_desc, &psy_cfg_supply);
	if (IS_ERR(battmgr->usb_psy))
		return dev_err_probe(dev, PTR_ERR(battmgr->usb_psy),
				     "failed to register USB power supply\n");
	bcdev->psy_list[PSY_TYPE_USB].psy = battmgr->usb_psy;

	if (battmgr->bcdev->variant == OPLUS_BATTMGR_SM8450)
		psy_desc = &sm8350_wls_psy_desc;
	else
		psy_desc = &sm8550_wls_psy_desc;

	battmgr->wls_psy = devm_power_supply_register(dev, psy_desc, &psy_cfg_supply);
	if (IS_ERR(battmgr->wls_psy))
		return dev_err_probe(dev, PTR_ERR(battmgr->wls_psy),
				     "failed to register wireless charing power supply\n");
	bcdev->psy_list[PSY_TYPE_WLS].psy = battmgr->wls_psy;

	ret = devm_work_autocancel(dev, &battmgr->enable_work,
				   oplus_battmgr_enable_worker);
	if (ret)
		return ret;

	battmgr->client = devm_pmic_glink_client_alloc(dev, PMIC_GLINK_OWNER_BATTMGR,
						       battery_chg_callback,
						       qcom_battmgr_pdr_notify,
						       battmgr);
	if (IS_ERR(battmgr->client))
		return PTR_ERR(battmgr->client);

	pmic_glink_client_register(battmgr->client);

	return 0;
}

static const struct auxiliary_device_id oplus_battmgr_id_table[] = {
	{ .name = "pmic_glink.oplus-power-supply", },
	{},
};
MODULE_DEVICE_TABLE(auxiliary, oplus_battmgr_id_table);

static struct auxiliary_driver oplus_battmgr_driver = {
	.name = "oplus_pmic_glink_power_supply",
	.probe = oplus_battmgr_probe,
	.id_table = oplus_battmgr_id_table,
};

module_auxiliary_driver(oplus_battmgr_driver);

MODULE_DESCRIPTION("OnePlus PMIC GLINK battery manager driver");
MODULE_LICENSE("GPL");
