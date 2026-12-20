#ifndef _OPLUS_CHARGER_H_
#define _OPLUS_CHARGER_H_

#define OEM_OPCODE_READ_BUFFER    0x10000
#define BCC_OPCODE_READ_BUFFER    0x10003
#define PPS_OPCODE_READ_BUFFER    0x10004
#define TRACK_OPCODE_READ_BUFFER     0x10005
#define AP_OPCODE_READ_BUFFER     0x10006
#define AP_OPCODE_WRITE_BUFFER    0x10008
#define OPLUS_OPCODE_GET_SINK_MSG 0x10009
#define OEM_READ_WAIT_TIME_MS    500
#define MAX_OEM_PROPERTY_DATA_SIZE 128
#define AP_READ_WAIT_TIME_MS      1000
#define MAX_AP_PROPERTY_DATA_SIZE 512
#define AP_UFCS_WAIT_TIME_MS      500
#define MAX_UFCS_CAPS_ITEM        16
#define MAX_REVERSE_CHG_MSG_ITEM  16

#define OPLUS_OPCODE_SET_REQ                       0X0300
#define OPLUS_OPCODE_GET_REQ                       0X0301

#define chg_info(fmt, ...)                                                     \
	printk(KERN_INFO "[OPLUS_CHG][%s]" fmt, __func__, ##__VA_ARGS__)

#define chg_debug(fmt, ...)                                                    \
	printk(KERN_NOTICE "[OPLUS_CHG][%s]" fmt, __func__, ##__VA_ARGS__)

#define chg_err(fmt, ...)                                                      \
	printk(KERN_ERR "[OPLUS_CHG][%s]" fmt, __func__, ##__VA_ARGS__)

#define charger_xlog_printk(num, fmt, ...)                                                                             \
	do {                                                                                                           \
			printk(KERN_NOTICE pr_fmt("[OPLUS_CHG][%s]" fmt), __func__, ##__VA_ARGS__);                    \
	} while (0)

#define OPLUS_PD_TYPE_CHECK_INTERVAL round_jiffies_relative(msecs_to_jiffies(1500))
#define OPLUS_HVDCP_DISABLE_INTERVAL round_jiffies_relative(msecs_to_jiffies(15000))
#define OPLUS_HVDCP_DETECT_TO_DETACH_TIME 3600
#define CPU_CLOCK_TIME_MS	1000000
#define OEM_MISC_CTL_DATA_PAIR(cmd, enable) ((enable ? 0x3 : 0x1) << cmd)
#define FLASH_SCREEN_CTRL_OTA		0X01
#define FLASH_SCREEN_CTRL_DTSI	0X02
#define LCM_CHECK_COUNT  3
#define CHG_OPS_LEN 64

#define PDO_9V 9000
#define PDO_5V 5000
#define PDO_2A 2000
#define PDO_3A 3000

#define OPLUS_CHG_UPDATE_INTERVAL_SEC			5
#define OPLUS_CHG_UPDATE_NO_CHARGE_INTERVAL_SEC		10
/* first run after init 10s */
#define OPLUS_CHG_UPDATE_INIT_DELAY	round_jiffies_relative(msecs_to_jiffies(500))
/* update cycle 5s */
#define OPLUS_CHG_UPDATE_INTERVAL(time)	round_jiffies_relative(msecs_to_jiffies(time * 1000))

enum oplus_battmgr_variant {
	OPLUS_BATTMGR_SM8450,
	OPLUS_BATTMGR_SM8550,
	OPLUS_BATTMGR_SM8650,
	OPLUS_BATTMGR_SM8750,
};

enum oplus_opcodes {
	/* opcode for battery charger */
	BC_SET_NOTIFY_REQ 	= 0x4,
	BC_NOTIFY_IND	  	= 0x7,
	BC_BATTERY_STATUS_GET 	= 0x30,
	BC_BATTERY_STATUS_SET,
	BC_USB_STATUS_GET,
	BC_USB_STATUS_SET,
	BC_WLS_STATUS_GET,
	BC_WLS_STATUS_SET,
	BC_SHIP_MODE_REQ_SET,
	BC_WLS_FW_CHECK_UPDATE 	= 0x40,
	BC_WLS_FW_PUSH_BUF_REQ,
	BC_WLS_FW_UPDATE_STATUS_RESP,
	BC_WLS_FW_PUSH_BUF_RESP,
	BC_WLS_FW_GET_VERSION,
	BC_SHUTDOWN_NOTIFY	= 0x47,
	BC_GENERIC_NOTIFY 	= 0x80,
};

enum oplus_notifications {
	BC_VOOC_STATUS_GET	= 0x48,
	BC_VOOC_STATUS_SET,
	BC_OTG_ENABLE	= 0x50,
	BC_OTG_DISABLE,
	BC_VOOC_VBUS_ADC_ENABLE,
	BC_CID_DETECT,
	BC_QC_DETECT,
	BC_TYPEC_STATE_CHANGE,
	BC_PD_SVOOC,
	BC_PLUGIN_IRQ,
	BC_APSD_DONE,
	BC_CHG_STATUS_GET,
	BC_PD_SOFT_RESET,
	BC_CHG_STATUS_SET = 0x60,
	BC_ADSP_NOTIFY_AP_SUSPEND_CHG,
	BC_ADSP_NOTIFY_AP_CP_BYPASS_INIT,
	BC_ADSP_NOTIFY_AP_CP_MOS_ENABLE,
	BC_ADSP_NOTIFY_AP_CP_MOS_DISABLE,
	BC_PPS_OPLUS,
	BC_ADSP_NOTIFY_TRACK,
	BC_ABNORMAL_PD_SVOOC_ADAPTER,
	BC_UFCS_TEST_MODE_TRUE,
	BC_UFCS_TEST_MODE_FALSE,
	BC_UFCS_POWER_READY,
	BC_UFCS_HANDSHAKE_OK,
	BC_VOOC_GAN_MOS_ERROR,
	BC_UFCS_DISABLE_MOS,
	BC_UFCS_PDO_READY,
	BC_UFCS_VERIFY_AUTH_READY,
	BC_UFCS_VDM_EMARK_READY,
	BC_UFCS_PWR_INFO_READY,
	BC_BATTERY_RESET_START,
	PD_SOURCECAP_DONE,
	REQUEST_QOS,
	RELEASE_QOS,
	HMAC_UPDATE,
	BC_POWER_ROLE_STATUS,
	UFCS_EXIT_MODE_NOTIFY,
	PD_CONNECT_HARD_RESET,
	GAUGE_INITED = 0X90,
};

enum {
	OPLUS_PROPERTY_SET_ICL = 0,
	OPLUS_PROPERTY_SET_FCC,
	OPLUS_PROPERTY_CHARGING_ENABLE,
	OPLUS_PROPERTY_SET_VSYS_MIN,
	OPLUS_PROPERTY_SET_SMB_FIXED_FREQUENCY,
	OPLUS_USB_INPUT_CURRENT_LIMIT,
	OPLUS_USB_ONLINE,
	OPLUS_USB_TYPE,
	OPLUS_USB_SUBTYPE, /*usb subtype, 0-unkonw, 1-vooc, 2-svooc, 3-pd, 4-qc*/
	OPLUS_USB_VBUS_COLLAPSE_STATUS, /*vbus collapse status, 0-ok, 1-collapse*/
	OPLUS_USB_VOOC_STATUS, /**<notify vooc status>*/
	OPLUS_USB_VOOCPHY_ENABLE, /**<ap enable voocphy>*/
	OPLUS_USB_OTG_AP_ENABLE, /*<ap enable otg>*/
	OPLUS_USB_OTG_SWITCH,	/*<otg switch>*/
	OPLUS_USB_RELEASE_FIXED_FREQUENCE,	/*<sm1399 release fixed frequence>*/
	OPLUS_USB_TYPEC_CC_ORIENTATION, /*<typec_cc_orientation>*/
	OPLUS_USB_CID_STATUS, /*<cid status>*/
	OPLUS_USB_TYPEC_MODE, /*<typec_mode>*/
	OPLUS_USB_TYPEC_SINKONLY, /*<typec_mode_sinkonly>*/
	OPLUS_USB_OTG_VBUS_REGULATOR_ENABLE, /*<otg vbus>*/
	OPLUS_USB_VOOC_CHG_PARAM_INFO, /*<chg param info>*/
	OPLUS_USB_VOOC_FAST_CHG_TYPE,
	OPLUS_USB_DEBUG_REG,
	OPLUS_USB_VOOCPHY_RESET_AGAIN,
	OPLUS_USB_SUSPEND_PMIC,
	OPLUS_USB_OEM_MISC_CTL,
	OPLUS_USB_CCDETECT_HAPPENED,
	OPLUS_USB_GET_PPS_TYPE,
	OPLUS_USB_GET_PPS_STATUS,
	OPLUS_USB_SET_PPS_VOLT,
	OPLUS_USB_SET_PPS_CURR,
	OPLUS_USB_GET_PPS_MAX_CURR,
	OPLUS_USB_PPS_READ_VBAT0_VOLT,
	OPLUS_USB_PPS_CHECK_BTB_TEMP,
	OPLUS_USB_PPS_MOS_CTRL,
	OPLUS_USB_PPS_CP_MODE_INIT,
	OPLUS_USB_PPS_CHECK_AUTHENTICATE,
	OPLUS_USB_PPS_GET_AUTHENTICATE,
	OPLUS_USB_PPS_GET_CP_VBUS,
	OPLUS_USB_PPS_GET_CP_MASTER_IBUS,
	OPLUS_USB_PPS_GET_CP_SLAVE_IBUS,
	OPLUS_USB_PPS_MOS_SLAVE_CTRL,
	OPLUS_USB_PPS_GET_R_COOL_DOWN,
	OPLUS_USB_PPS_GET_DISCONNECT_STATUS,
	OPLUS_USB_PPS_VOOCPHY_ENABLE,
	OPLUS_USB_IN_STATUS,
	OPLUS_USB_GET_BATT_CURR,
	OPLUS_USB_PPS_FORCE_SVOOC,
	OPLUS_USB_SET_OVP_CFG,
	OPLUS_USB_SET_UFCS,
	OPLUS_USB_SET_UFCS_VOLT,
	OPLUS_USB_SET_UFCS_CURRENT,
	OPLUS_USB_GET_UFCS_STATUS,
	OPLUS_USB_GET_UFCS_DEV_INFO_L,
	OPLUS_USB_GET_UFCS_DEV_INFO_H,
	OPLUS_USB_SET_UFCS_WD_TIME,
	OPLUS_USB_SET_UFCS_EXIT,
	OPLUS_USB_GET_UFCS_SRC_INFO_L,
	OPLUS_USB_GET_UFCS_SRC_INFO_H,
	OPLUS_USB_OTG_BOOST_CURRENT,
	OPLUS_USB_SNS_STATUS,
	OPLUS_USB_SET_UFCS_SM_PERIOD,
	OPLUS_USB_SET_RERUN_AICL,
	OPLUS_USB_SET_AICL_VOL,
	OPLUS_USB_GET_AICL_VOL,
	OPLUS_USB_SET_PLC_STATUS,
	OPLUS_CHARGE_CONTROL_LIMIT,
	OPLUS_BATTERY_TEMP,
	OPLUS_CAPACITY,
	OPLUS_CHARGER_COUNTER,
	OPLUS_CHG_EN,
	OPLUS_SET_PDO,
	OPLUS_SET_QC,
	OPLUS_SET_SHIP_MODE,
	OPLUS_SET_COOL_DOWN,
	OPLUS_SET_MATCH_TEMP,
	OPLUS_BATTERY_AUTH,
	OPLUS_RTC_SOC,
	OPLUS_UEFI_INPUT_CURRENT,
	OPLUS_UEFI_PRE_CHG_CURRENT,
	OPLUS_UEFI_CHG_EN,
	OPLUS_UEFI_LOAD_ADSP,
	OPLUS_UEFI_SET_VSYSTEM_MIN,
	OPLUS_SEND_CHG_STATUS,
	OPLUS_BATT_GAGUE_INIT,
	OPLUS_UPDATE_SOC_SMOOTH_PARAM,
	OPLUS_BATTERY_HMAC,
	OPLUS_SET_BCC_CURRENT,
	OPLUS_ZY0603_CHECK_RC_SFR,
	OPLUS_ZY0603_SOFT_RESET,
	OPLUS_AFI_UPDATE_DONE,
	OPLUS_UI_SOC,
	OPLUS_AP_FASTCHG_ALLOW,
	OPLUS_SET_VOOC_CURVE_NUM,
	OPLUS_SET_BAT_FULL_CURRENT,
	OPLUS_DEEP_DISCHG_COUNT,
	OPLUS_DEEP_TERM_VOLT,
	OPLUS_SET_FIRST_USAGE_DATE,
	OPLUS_SET_UI_CYCLE_COUNT,
	OPLUS_SET_UI_SOH,
	OPLUS_SET_USED_FLAG,
	OPLUS_LAST_CC,
	OPLUS_GET_UFCS_RUNNING_STATE,
	OPLUS_VOLTAGE_MIN,
	OPLUS_VOLTAGE_MAX, /**< Vfloat in uV >*/
	OPLUS_SET_CHG_PATH,
	OPLUS_GET_CHG_PATH_STATUS,
	OPLUS_GET_CAR_C,
	OPLUS_SET_CAR_C_CLEAR,
	OPLUS_GET_VCT,
	OPLUS_SET_VCT,
	OPLUS_SET_FULL,
	OPLUS_SET_CUV_STATE,
	OPLUS_GET_CUV_STATE,
	OPLUS_DC_BOOST_EN,
	OPLUS_DC_INPUT_CURRENT_LIMIT,
	OPLUS_DC_CHARGE_ENABLE,
	OPLUS_DC_BOOST_VOLTAGE,
	OPLUS_DC_AICL_ENABLE,
	OPLUS_DC_AICL_RERUN,
	OPLUS_DC_BOOST_CURRENT,
	OPLUS_GET_PD_SVOOC,
	OPLUS_SET_UART_LOG_ENABLE,
	OPLUS_SET_PD_ENABLE,
	OPLUS_GET_SOC_CENTI,
	OPLUS_SET_TRUE_FCC,
	OPLUS_USB_GET_POWER_ROLE,
	OPLUS_SET_COMMON_CHG,
	OPLUS_CHECK_FG,
	OPLUS_PROPERTY_MAX,
} oplus_property_type_e;



#define MAX_STR_LEN			128
#define BC_WAIT_TIME_MS			2500/* sjc 1K->2K */
#define WLS_FW_PREPARE_TIME_MS		300
#define WLS_FW_WAIT_TIME_MS		500
#define WLS_FW_BUF_SIZE			128
#define DEFAULT_RESTRICT_FCC_UA		1000000

struct battery_charger_req_msg {
	struct pmic_glink_hdr	hdr;
	u32			battery_id;
	u32			property_id;
	u32			value;
};

struct battery_charger_resp_msg {
	struct pmic_glink_hdr	hdr;
	u32			property_id;
	u32			value;
	u32			ret_code;
};

struct battery_model_resp_msg {
	struct pmic_glink_hdr	hdr;
	u32			property_id;
	char			model[MAX_STR_LEN];
};

struct wireless_fw_check_req {
	struct pmic_glink_hdr	hdr;
	u32			fw_version;
	u32			fw_size;
	u32			fw_crc;
};

struct wireless_fw_check_resp {
	struct pmic_glink_hdr	hdr;
	u32			ret_code;
};

struct wireless_fw_push_buf_req {
	struct pmic_glink_hdr	hdr;
	u8			buf[WLS_FW_BUF_SIZE];
	u32			fw_chunk_id;
};

struct wireless_fw_push_buf_resp {
	struct pmic_glink_hdr	hdr;
	u32			fw_update_status;
};

struct wireless_fw_update_status {
	struct pmic_glink_hdr	hdr;
	u32			fw_update_done;
};

struct wireless_fw_get_version_req {
	struct pmic_glink_hdr	hdr;
};

struct wireless_fw_get_version_resp {
	struct pmic_glink_hdr	hdr;
	u32			fw_version;
};

struct battery_charger_ship_mode_req_msg {
	struct pmic_glink_hdr	hdr;
	u32			ship_mode_type;
};

enum psy_type {
	PSY_TYPE_BATTERY,
	PSY_TYPE_USB,
	PSY_TYPE_WLS,
	PSY_TYPE_OPLUS,
	PSY_TYPE_MAX,
};

struct psy_state {
	struct power_supply	*psy;
	char			*model;
	const int		*map;
	u32			*prop;
	u32			prop_count;
	u32			opcode_get;
	u32			opcode_set;
};

struct oem_read_buffer_req_msg {
	struct pmic_glink_hdr hdr;
	u32 data_size;
};

struct oem_read_buffer_resp_msg {
	struct pmic_glink_hdr hdr;
	u32 data_buffer[MAX_OEM_PROPERTY_DATA_SIZE];
	u32 data_size;
};

struct oplus_ap_read_ufcs_req_msg {
	struct pmic_glink_hdr hdr;
	u32 data_size;
	u32 msg_id;
};

struct oplus_ap_read_ufcs_resp_msg {
	struct pmic_glink_hdr hdr;
	u64 data_buffer[MAX_UFCS_CAPS_ITEM];
	u32 data_size;
	u32 msg_id;
};

struct oplus_ap_read_req_msg {
	struct pmic_glink_hdr hdr;
	u32 message_id;
	u32 value;
};

struct oplus_ap_read_buffer_resp_msg {
	struct pmic_glink_hdr hdr;
	u32 message_id;
	u8 data_buffer[MAX_AP_PROPERTY_DATA_SIZE];
	u32 data_size;
};

#define PPS_PDO_MAX 7
#define PD_PDO_VOL(pdo)           (pdo * 50)
#define PD_PDO_CURR_MAX(pdo)      (pdo * 10)

typedef union
{
	u32 pdo_data;
	struct {
		u32 max_current10ma              : 10;    /*bit [ 9: 0]*/
		u32 voltage50mv                  : 10;    /*bit [19:10]*/
		u32 peak_current                 : 2;    /*bit [21:20]*/
		u32                              : 1;    /*bit [22:22]*/
		u32 epr_mode_capable             : 1;    /*bit [23:23]*/
		u32 unchunked_ext_msg_supported  : 1;    /*bit [24:24]*/
		u32 dual_role_data               : 1;    /*bit [25:25]*/
		u32 usb_comm_capable             : 1;    /*bit [26:26]*/
		u32 unconstrained_pwer           : 1;    /*bit [27:27]*/
		u32 usb_suspend_supported        : 1;    /*bit [28:28]*/
		u32 dual_role_power              : 1;    /*bit [29:29]*/
		u32 pdo_type                     : 2;    /*bit [31:30]*/
	};
} pd_msg_data;

struct oplus_opcode_usb {
	unsigned int current_limit;
	bool online;
	unsigned int usb_type;
	unsigned int usb_subtype;
	bool vbus_collapse;
	unsigned int vooc_status;
	unsigned int typec_cc_orientation;
	unsigned int cid_status;
	unsigned int typec_mode;
	unsigned int typec_mode_sinkonly;
	bool otg_vbus;
	unsigned int chg_param_info;
};

struct oplus_opcode {
	struct oplus_opcode_usb usb;
};

struct oplus_battmgr_usb {
	unsigned int usb_in_status;
	unsigned int usb_sns_status;
	unsigned int usb_suspend_pmic;
	unsigned int usb_subtype;
};

struct oplus_chg_mod {
	const struct oplus_chg_mod_desc *desc;

	char **supplied_to;
	size_t num_supplicants;

	struct device_node *of_node;
	void *drv_data;

	/* private */
	struct device dev;
	struct work_struct changed_work;
	struct delayed_work deferred_register_work;
	struct atomic_notifier_head *notifier;
	spinlock_t changed_lock;
	bool changed;
	bool initialized;
	bool removing;
	atomic_t use_cnt;
	struct list_head list;
};

struct oplus_custom_gpio_pinctrl {
	int vchg_trig_gpio;
	int ccdetect_gpio;
	struct gpio_desc *otg_boost_en_gpio;
	struct gpio_desc *otg_ovp_en_gpio;
	int tx_boost_en_gpio;
	int tx_ovp_en_gpio;
	int wrx_ovp_off_gpio;
	int mcu_en_gpio;
	struct mutex pinctrl_mutex;
	struct mutex switch1_pinctrl_mutex;
	struct pinctrl *vchg_trig_pinctrl;
	struct pinctrl_state *vchg_trig_default;
	struct pinctrl		*ccdetect_pinctrl;
	struct pinctrl_state	*ccdetect_active;
	struct pinctrl_state	*ccdetect_sleep;
	struct pinctrl			*usbtemp_l_gpio_pinctrl;
	struct pinctrl_state	*usbtemp_l_gpio_default;
	struct pinctrl			*usbtemp_r_gpio_pinctrl;
	struct pinctrl_state	*usbtemp_r_gpio_default;
	struct pinctrl			*subboard_temp_gpio_pinctrl;
	struct pinctrl_state	*subboard_temp_gpio_default;
	struct pinctrl		*batt1_con_therm_gpio_pinctrl;
	struct pinctrl_state	*batt1_con_therm_gpio_default;
	struct pinctrl		*otg_boost_en_pinctrl;
	struct pinctrl_state	*otg_boost_en_active;
	struct pinctrl_state	*otg_boost_en_sleep;
	struct pinctrl		*otg_ovp_en_pinctrl;
	struct pinctrl_state	*otg_ovp_en_active;
	struct pinctrl_state	*otg_ovp_en_sleep;
	struct pinctrl		*tx_boost_en_pinctrl;
	struct pinctrl_state	*tx_boost_en_active;
	struct pinctrl_state	*tx_boost_en_sleep;
	struct pinctrl		*tx_ovp_en_pinctrl;
	struct pinctrl_state	*tx_ovp_en_active;
	struct pinctrl_state	*tx_ovp_en_sleep;
	struct pinctrl		*wrx_ovp_off_pinctrl;
	struct pinctrl_state	*wrx_ovp_off_active;
	struct pinctrl_state	*wrx_ovp_off_sleep;
	struct pinctrl		*mcu_en_pinctrl;
	struct pinctrl_state *mcu_en_active;
	struct pinctrl_state *mcu_en_sleep;
};

struct oplus_chg_limits {
	int force_input_current_ma;
	int input_current_cdp_ma;
	int input_current_charger_ma;
	int pd_input_current_charger_ma;
	int default_pd_input_current_charger_ma;
	int qc_input_current_charger_ma;
	int default_qc_input_current_charger_ma;
	int input_current_usb_ma;
	int input_current_camera_ma;
	int input_current_calling_ma;
	int input_current_led_ma;
	int input_current_cool_down_ma;
	int input_current_vooc_led_ma_high;
	int input_current_vooc_led_ma_warm;
	int input_current_vooc_led_ma_normal;
	int vooc_high_bat_decidegc; /*>=45C*/
	int input_current_vooc_ma_high;
	int default_input_current_vooc_ma_high;
	int vooc_warm_bat_decidegc; /*38C*/
	int vooc_warm_bat_decidegc_antishake; /*38C*/
	int input_current_vooc_ma_warm;
	int default_input_current_vooc_ma_warm;
	int vooc_normal_bat_decidegc; /*34C*/
	int vooc_normal_bat_decidegc_antishake;
	int input_current_vooc_ma_normal; /*<34c*/
	int default_input_current_vooc_ma_normal;
	int charger_current_vooc_ma_normal;
	int iterm_ma;
	int sub_iterm_ma;
	bool iterm_disabled;
	int recharge_mv;
	int batt_full_time;
	int usb_high_than_bat_decidegc; /*10C*/
	int removed_bat_decidegc; /*-19C*/
	int cold_bat_decidegc; /*-20C*/
	int temp_cold_vfloat_mv;
	int temp_cold_fastchg_current_ma;
	int temp_cold_fastchg_current_ma_high;
	int temp_cold_fastchg_current_ma_low;
	int pd_temp_cold_fastchg_current_ma_high;
	int pd_temp_cold_fastchg_current_ma_low;
	int qc_temp_cold_fastchg_current_ma_high;
	int qc_temp_cold_fastchg_current_ma_low;

	int freeze_bat_decidegc; /*-10C*/
	int temp_freeze_fastchg_current_ma;
	int temp_freeze_fastchg_current_ma_high;
	int temp_freeze_fastchg_current_ma_low;
	int pd_temp_freeze_fastchg_current_ma_high;
	int pd_temp_freeze_fastchg_current_ma_low;
	int qc_temp_freeze_fastchg_current_ma_high;
	int qc_temp_freeze_fastchg_current_ma_low;

	int little_cold_bat_decidegc; /*0C*/
	int temp_little_cold_vfloat_mv;
	int temp_little_cold_fastchg_current_ma;
	int temp_little_cold_fastchg_current_ma_high;
	int temp_little_cold_fastchg_current_ma_low;
	int pd_temp_little_cold_fastchg_current_ma_high;
	int pd_temp_little_cold_fastchg_current_ma_low;
	int qc_temp_little_cold_fastchg_current_ma_high;
	int qc_temp_little_cold_fastchg_current_ma_low;
	int cool_bat_decidegc; /*5C*/
	int temp_cool_vfloat_mv;
	int temp_cool_fastchg_current_ma_high;
	int temp_cool_fastchg_current_ma_low;
	int pd_temp_cool_fastchg_current_ma_high;
	int pd_temp_cool_fastchg_current_ma_low;
	int qc_temp_cool_fastchg_current_ma_high;
	int qc_temp_cool_fastchg_current_ma_low;
	int little_cool_bat_decidegc; /*12C*/
	int temp_little_cool_vfloat_mv;
	int temp_little_cool_fastchg_current_ma;
	int temp_little_cool_fastchg_current_ma_high;
	int temp_little_cool_fastchg_current_ma_low;
	int pd_temp_little_cool_fastchg_current_ma;
	int pd_temp_little_cool_fastchg_current_ma_high;
	int pd_temp_little_cool_fastchg_current_ma_low;
	int qc_temp_little_cool_fastchg_current_ma;
	int qc_temp_little_cool_fastchg_current_ma_high;
	int qc_temp_little_cool_fastchg_current_ma_low;
	int normal_bat_decidegc; /*16C*/
	int temp_normal_fastchg_current_ma;
	int temp_normal_fastchg_current_ma_high;
	int temp_normal_fastchg_current_ma_low;
	int pd_temp_normal_fastchg_current_ma;
	int pd_temp_normal_fastchg_current_ma_high;
	int pd_temp_normal_fastchg_current_ma_low;
	int qc_temp_normal_fastchg_current_ma;

	int normal_phase1_bat_decidegc; /* 16C ~ 22C */
	int temp_normal_phase1_vfloat_mv;
	int temp_normal_phase1_fastchg_current_ma;
	int normal_phase2_bat_decidegc; /* 22C ~ 34C */
	int temp_normal_phase2_vfloat_mv;
	int temp_normal_phase2_fastchg_current_ma_high;
	int temp_normal_phase2_fastchg_current_ma_low;
	int normal_phase3_bat_decidegc; /* 34 ~ 37C */
	int temp_normal_phase3_vfloat_mv;
	int temp_normal_phase3_fastchg_current_ma_high;
	int temp_normal_phase3_fastchg_current_ma_low;
	int normal_phase4_bat_decidegc; /* 37C ~ 40C */
	int temp_normal_phase4_vfloat_mv;
	int temp_normal_phase4_fastchg_current_ma_high;
	int temp_normal_phase4_fastchg_current_ma_low;
	int normal_phase5_bat_decidegc; /* 40C ~ 42C */
	int temp_normal_phase5_vfloat_mv;
	int temp_normal_phase5_fastchg_current_ma;
	int normal_phase6_bat_decidegc; /*42C_45C*/
	int temp_normal_phase6_vfloat_mv;
	int temp_normal_phase6_fastchg_current_ma;

	int temp_normal_vfloat_mv;
	int warm_bat_decidegc; /*45C*/
	int temp_warm_vfloat_mv;
	int temp_warm_fastchg_current_ma;
	int temp_warm_fastchg_current_ma_led_on;
	int pd_temp_warm_fastchg_current_ma;
	int qc_temp_warm_fastchg_current_ma;
	int hot_bat_decidegc; /*53C*/
	int non_standard_vfloat_mv;
	int non_standard_fastchg_current_ma;
	int max_chg_time_sec;
	int charger_hv_thr;
	int charger_recv_thr;
	int charger_lv_thr;
	int vbatt_full_thr;
	int vbatt_hv_thr;
	int vfloat_step_mv;
	int vfloat_sw_set;
	int vfloat_over_counts;
	int non_standard_vfloat_sw_limit; /*sw full*/
	int cold_vfloat_sw_limit;
	int little_cold_vfloat_sw_limit;
	int cool_vfloat_sw_limit;
	int little_cool_vfloat_sw_limit;
	int normal_vfloat_sw_limit;
	int warm_vfloat_sw_limit;
	int led_high_bat_decidegc; /*>=37C*/
	int led_high_bat_decidegc_antishake;
	int input_current_led_ma_high;
	int led_warm_bat_decidegc; /*35C*/
	int led_warm_bat_decidegc_antishake;
	int input_current_led_ma_warm;
	int input_current_led_ma_normal; /*<35c*/
	int short_c_bat_vfloat_mv;
	int short_c_bat_fastchg_current_ma;
	int short_c_bat_vfloat_sw_limit;
	bool sw_vfloat_over_protect_enable; /*vfloat over check*/
	int non_standard_vfloat_over_sw_limit;
	int cold_vfloat_over_sw_limit;
	int little_cold_vfloat_over_sw_limit;
	int cool_vfloat_over_sw_limit;
	int little_cool_vfloat_over_sw_limit;
	int normal_vfloat_over_sw_limit;
	int warm_vfloat_over_sw_limit;
	int normal_vterm_hw_inc;
	int non_normal_vterm_hw_inc;
	int vbatt_pdqc_to_5v_thr;
	int vbatt_pdqc_to_9v_thr;
	int tbatt_pdqc_to_5v_thr;
	int tbatt_pdqc_to_9v_thr;
	int ff1_normal_fastchg_ma;
	int ff1_warm_fastchg_ma;
	int ff1_exit_step_ma; /*<=35C,700ma*/
	int ff1_warm_exit_step_ma;
	int sub_ff1_exit_step_ma; /*<=35C,700ma*/
	int sub_ff1_warm_exit_step_ma;
	int ffc2_temp_low_decidegc; /*<16C*/
	int ffc2_temp_high_decidegc; /*>=40C*/
	int ffc2_warm_fastchg_ma; /*35~40C,750ma	*/
	int ffc2_temp_warm_decidegc; /*35C*/
	int ffc2_normal_fastchg_ma; /*<=35C,700ma*/
	int ffc2_exit_step_ma; /*<=35C,700ma*/
	int ffc2_warm_exit_step_ma;
	int sub_ffc2_exit_step_ma; /*<=35C*/
	int sub_ffc2_warm_exit_step_ma;
	int ffc1_normal_vfloat_sw_limit; /* 4.45V */
	int ffc1_warm_vfloat_sw_limit;
	int ffc2_normal_vfloat_sw_limit;
	int ffc2_warm_vfloat_sw_limit;
	int ffc_temp_normal_vfloat_mv; /* 4.5v */
	int ffc2_temp_warm_vfloat_mv;
	int ffc_temp_warm_vfloat_mv;
	int ffc1_temp_normal_vfloat_mv; /* 4.5v */
	int ffc2_temp_normal_vfloat_mv; /* 4.5v */
	int ffc_normal_vfloat_over_sw_limit; /* 4.5v */
	int ffc_warm_vfloat_over_sw_limit;
	int ffc1_normal_vfloat_over_sw_limit;		/* 4.5V */
	int ffc2_normal_vfloat_over_sw_limit;		/* 4.5V */
	int default_ffc1_normal_vfloat_sw_limit;
	int default_ffc1_warm_vfloat_sw_limit;
	int default_ffc2_normal_vfloat_sw_limit;
	int default_ffc2_warm_vfloat_sw_limit;
	int default_iterm_ma; /*16~45 default value*/
	int default_sub_iterm_ma; /*16~45 default value*/
	int default_temp_normal_fastchg_current_ma;
	int default_normal_vfloat_sw_limit;
	int default_temp_normal_vfloat_mv;
	int default_normal_vfloat_over_sw_limit;
	int default_temp_little_cool_fastchg_current_ma; /* 12 ~ 16 */
	int default_little_cool_vfloat_sw_limit;
	int default_temp_little_cool_vfloat_mv;
	int default_little_cool_vfloat_over_sw_limit;
	int default_temp_little_cool_fastchg_current_ma_high;
	int default_temp_little_cool_fastchg_current_ma_low;
	int default_temp_little_cold_fastchg_current_ma_high; /* 0 ~ 5 */
	int default_temp_little_cold_fastchg_current_ma_low;
	int default_temp_cold_fastchg_current_ma_high;
	int default_temp_cold_fastchg_current_ma_low;
	int default_temp_cool_fastchg_current_ma_high; /* 5 ~ 12 */
	int default_temp_cool_fastchg_current_ma_low;
	int default_temp_warm_fastchg_current_ma; /* 44 ~ 53 */
	int default_input_current_charger_ma;
};

struct tbatt_normal_anti_shake {
	int phase1_bound;
	int phase2_bound;
	int phase3_bound;
	int phase4_bound;
	int phase5_bound;
	int phase6_bound;
};

struct tbatt_anti_shake {
	int cold_bound;
	int freeze_bound;
	int little_cold_bound;
	int cool_bound;
	int little_cool_bound;
	int normal_bound;
	int warm_bound;
	int hot_bound;
	int overtemp_bound;
};

struct oplus_chg_full_data {
	bool hw_full;
	bool sub_hw_full;
	int vbat_counts_hw;
	int sub_vbat_counts_hw;
	int clear_full_check_count;
};

struct oplus_chg_chip {
	struct delayed_work check_pd_svooc_work;

	bool check_pd_svooc_complete;
	int pd_curr_max;
	int pd_svooc;
	int pd_chging;
	int pd_volt;
	int pps_to_pd_chging;
	int ibat_save[10];

	int icharging;
	int soc;
	int tbatt_temp;
	int stop_chg;
	int mmi_fastchg;

	int unwakelock_chg;
	bool allow_swtich_to_fastchg;

	bool slave_charger_enable;
	bool support_shipmode_in_chgic;
	bool not_support_usb_btb;
	int read_by_reg;

	bool chging_on;
	bool in_rechging;
	bool adsp_notify_ap_suspend;
	bool voocphy_notify_ap_suspend;
	bool first_enabled_adspvoocphy;
	int charging_state;

	bool usbtemp_check;
	bool usbtemp_wq_init_finished;
	bool wireless_support;
	bool wpc_no_chargerpump;
	bool charger_exist;
	bool pre_charger_exist;
	int charger_type;
	int charger_subtype;
	int real_charger_type;
	int charger_volt;
	int charger_volt_pre;
	int charger_current_pre;
	int sw_full_count;
	bool sw_full;
	bool hw_full_by_sw;
	bool hw_full;
	bool rechg_soc_en;
	bool uisoc_down_in_full;
	bool rechg_now;
	int rechg_soc;
	int sw_sub_batt_full_count;
	bool sw_sub_batt_full;
	bool hw_sub_batt_full_by_sw;
	bool hw_sub_batt_full;

	int batt_volt;
	int vbatt_num;
	int batt_volt_max;
	int batt_volt_min;

	bool authenticate;
	bool hmac;

	bool otg_online;
	bool otg_switch;
	bool ui_otg_switch;
	int mmi_chg;

	bool is_abnormal_adapter;

	int voocphy_support;

	bool pd_disable;
	bool support_wd0;
	int notify_flag;
	int qc_abnormal_check_count;

	bool fg_soft_reset_done;
	int fg_soft_reset_fail_cnt;
	int fg_check_ibat_cnt;

	struct oplus_chg_limits limits;
	struct tbatt_anti_shake anti_shake_bound;
	struct tbatt_normal_anti_shake tbatt_normal_anti_shake_bound;
	struct oplus_chg_full_data full_data;

	bool support_usbtemp_protect_v2;
	bool usbtemp_change_across_unplug;
	int usbtemp_curr_status;
	int usbtemp_batt_current;
	int usbtemp_pre_batt_current;
	int usbtemp_batt_temp_low;
	int usbtemp_batt_temp_high;
	int usbtemp_ntc_temp_low;
	int usbtemp_ntc_temp_high;
	int usbtemp_temp_gap_low_with_batt_temp;
	int usbtemp_temp_gap_high_with_batt_temp;
	int usbtemp_temp_gap_low_without_batt_temp;
	int usbtemp_temp_gap_high_without_batt_temp;
	int usbtemp_rise_fast_temp_low;
	int usbtemp_rise_fast_temp_high;
	int usbtemp_rise_fast_temp_count_low;
	int usbtemp_rise_fast_temp_count_high;

	int usbtemp_cool_down_ntc_low;
	int usbtemp_cool_down_ntc_high;
	int usbtemp_cool_down_ntc_high1;
	int usbtemp_cool_down_ntc_high2;
	int usbtemp_cool_down_ntc_high3;

	int usbtemp_cool_down_gap_low;
	int usbtemp_cool_down_gap_high;
	int usbtemp_cool_down_recover_ntc_low;
	int usbtemp_cool_down_recover_ntc_high;
	int usbtemp_cool_down_recover_gap_low;
	int usbtemp_cool_down_recover_gap_high;
	int usbtemp_cool_down_recoup_high;
	int usbtemp_cool_down_recoup_low;
};

struct oplus_voocphy_manager {
	bool voocphy_dual_cp_support;
	bool voocphy_bidirect_cp_support;
	bool external_gauge_support;
	bool version_judge_support;
	bool impedance_calculation_newmethod;
	bool record_fastchg_end_soc;

	int batt_temp_plugin; //batt_temp at plugin
	int batt_soc_plugin; //batt_soc at plugin
	bool adapter_rand_start; //adapter checksum need start;
	bool adapter_check_ok;
	bool fastchg_allow;
	bool start_vaild_frame;
	bool ask_bat_model_finished;
	bool reply_bat_model_end;
	bool ask_vol_again;
	bool ignore_first_frame;
	bool ask_vooc3_detect;
	bool force_2a;
	bool force_2a_flag;
	bool force_3a;
	bool force_3a_flag;
	bool btb_temp_over;
	bool btb_err_first;
	bool vbatt_ovp_status;
	bool usb_bad_connect;
	bool fastchg_ing;
	bool fastchg_dummy_start;
	bool fastchg_start;
	bool fastchg_to_normal;
	bool fastchg_to_warm;
	bool adspvoocphy_fastchg_start;
	bool fastchg_to_warm_full;
	int fast_chg_type;
	int last_fast_chg_type;
	u32 adsp_voocphy_rx_data;
	bool fastchg_err_commu;
	bool fastchg_reactive;
	bool fastchg_real_allow;
	bool fastchg_commu_stop;
	bool fastchg_check_stop;
	bool fastchg_monitor_stop;
	bool fastchg_commu_ing;
	bool vooc_move_head;
	bool copycat_vooc_adapter;
	bool user_exit_fastchg;
	unsigned char fastchg_stage;
	bool fastchg_need_reset;
	bool fastchg_recovering;
	unsigned int fastchg_recover_cnt;

	int vooc_vbus_status;
	int vbus_vbatt;
	int adapter_type;
	unsigned int fastchg_notify_status;
};

struct battery_chg_dev {
	struct device *dev;

	struct qcom_battmgr *battmgr;

	enum oplus_battmgr_variant variant;

	struct psy_state psy_list[PSY_TYPE_MAX];

	struct oplus_chg_chip *chip;
	struct oplus_voocphy_manager *voocphy_chip;
	struct oplus_opcode oplus;
	struct oplus_battmgr_usb usb;
	struct oplus_custom_gpio_pinctrl oplus_custom_gpio;

	struct oplus_chg_mod *usb_ocm;

	u32 thermal_fcc_ua;
	u32 restrict_fcc_ua;
	u32 last_fcc_ua;
	u32 usb_icl_ua;

	bool restrict_chg_en;
	bool plugin_already_run;
	bool prev_usb_in_status;

	u32 *thermal_levels;
	const char *wls_fw_name;
	int curr_thermal_level;
	int num_thermal_levels;
	atomic_t state;
	int fake_soc;

	bool wls_fw_update_reqd;
	struct completion fw_buf_ack;
	struct completion fw_update_ack;
	u32 wls_fw_version;
	bool error_prop;


	int ccdetect_irq;
	struct work_struct plc_status_update_work;
	struct delayed_work publish_close_cp_item_work;
	struct delayed_work suspend_check_work;
	struct delayed_work adsp_voocphy_status_work;
	struct delayed_work adsp_voocphy_check_charger_out_work;
	struct delayed_work otg_init_work;
	struct delayed_work cid_status_change_work;
	struct delayed_work typec_state_change_work;
	struct delayed_work usbtemp_recover_work;
	struct delayed_work adsp_crash_recover_work;
	struct delayed_work crash_track_work;
	struct delayed_work voocphy_enable_check_work;
	struct delayed_work adsp_voocphy_enable_check_work;
	struct delayed_work otg_vbus_enable_work;
	struct delayed_work otg_status_check_work;
	struct delayed_work vbus_adc_enable_work;
	struct delayed_work plugin_irq_work;
	struct delayed_work usb_type_work;
	struct delayed_work recheck_input_current_work;
	struct delayed_work unsuspend_usb_work;
	struct delayed_work oem_lcm_en_check_work;
	struct delayed_work ctrl_lcm_frequency;
	struct delayed_work sourcecap_done_work;
	struct delayed_work pdo_update_work;
	struct delayed_work sourcecap_suspend_recovery_work;
	struct delayed_work update_pd_svooc_work;
	struct delayed_work iterm_timeout_work;
	struct delayed_work request_qos_work;
	struct delayed_work release_qos_work;
	struct work_struct wired_otg_enable_work;
	struct delayed_work gauge_register_work;
	struct delayed_work ufcs_reset_work;
	struct delayed_work update_common_charge_flag_work;
	struct delayed_work check_abnormal_usbin_status_work;
	struct delayed_work adsp_voocphy_err_work;
	struct delayed_work chg_status_send_work;
	int abnormal_usbin_count;
	struct delayed_work reverse_chg_svid_check_work;
	struct delayed_work source_pdo_check_work;
	bool qos_status;
	u32 oem_misc_ctl_data;
	bool oem_usb_online;
	bool oem_lcm_check;
	struct delayed_work voocphy_err_work;
	bool otg_prohibited;
	bool otg_online;
	bool is_chargepd_ready;
	bool pd_svooc;
	bool is_external_chg;
	// struct oplus_chg_iio iio;
	unsigned long long hvdcp_detect_time;
	unsigned long long hvdcp_detach_time;
	bool  hvdcp_detect_ok;
	bool hvdcp_disable;
	bool bc12_completed;
	bool ufcs_test_mode;
	bool ufcs_power_ready;
	bool ufcs_handshake_ok;
	bool ufcs_pdo_ready;
	bool ufcs_key_to_adsp_done;
	bool ufcs_verify_auth_ready;
	bool ufcs_power_info_ready;
	bool ufcs_vdm_emark_ready;
	bool ufcs_exiting;
	bool adapter_verify_auth;
	bool adspfg_i2c_reset_processing;
	bool adspfg_i2c_reset_notify_done;
	struct delayed_work hvdcp_disable_work;
	struct delayed_work pd_only_check_work;
	pd_msg_data pdo[PPS_PDO_MAX];
	bool voocphy_err_check;
	bool bypass_vooc_support;
	bool usb_aicl_enhance;
	bool soccp_support;
	bool qcom_gauge_cali_track_support;
	bool fg_register_flag;
	struct gauge_track_cali_info_s 	*pre_info;
	struct work_struct gauge_cali_track_by_plug_work;
	struct work_struct gauge_cali_track_by_full_work;
	struct mutex pre_info_lock;
	struct mutex cur_info_lock;

	struct mutex    read_buffer_lock;
	struct completion    oem_read_ack;
	struct oem_read_buffer_resp_msg  read_buffer_dump;
	u32 read_buffer_size;
	struct mutex    bcc_read_buffer_lock;
	struct completion    bcc_read_ack;
	struct oem_read_buffer_resp_msg  bcc_read_buffer_dump;
	int otg_scheme;
	int ffc_full_delta_iterm_ma;
	int ffc_full_delta_iterm_ma_low;
	bool common_charge_icl_support;
	int otg_boost_src;
	int otg_curr_limit_max;
	int otg_curr_limit_high;
	int otg_real_soc_min;
	int usbtemp_thread_100w_support;
	struct notifier_block ssr_nb;
	void *subsys_handle;
	int usb_in_status;
	int real_chg_type;

	bool adsp_voocphy_err_check;
	struct mutex chg_en_lock;
	bool chg_en;
	bool charge_configured;
	bool aicl_pending;
	bool protection_stopped;
	bool voltage_diff_stopped;
	bool battery_voltage_mismatch;
	u8 battery_voltage_diff_count;
	bool match_temp_valid;
	int match_temp;
	bool cid_status;
	bool force_svooc;
	bool adsp_notify_ap_suspend;
	bool usb_suspended;
	bool cp_bypass_initialized;
	bool cp_mos_enabled;

	struct delayed_work pd_type_check_work;
	bool status_wake_lock_on;
	bool pd_type_checked;

	bool usbtemp_check;


	struct delayed_work update_work;

};


enum oplus_ap_message_id {
	AP_MESSAGE_ACK,
	AP_MESSAGE_GET_GAUGE_REG_INFO,
	AP_MESSAGE_GET_GAUGE_CALIB_TIME,
	AP_MESSAGE_GET_GAUGE_BATTINFO,
	AP_MESSAGE_GET_LPD_INFO,
	AP_MESSAGE_GET_GAUGE_LIFETIME_STATUS,
	AP_MESSAGE_GET_GAUGE_LIFETIME_INFO,
	AP_MESSAGE_GET_GAUGE_R_INFO,
	AP_MESSAGE_GET_GAUGE_THREE_LEVEL_TERM_VOLT,
	AP_MESSAGE_MAX_SIZE = 32,
};

struct oplus_ap_write_req_msg {
	struct pmic_glink_hdr hdr;
	u32 message_id;
	u8 data_buffer[MAX_AP_PROPERTY_DATA_SIZE];
	u32 data_size;
};

struct oplus_ap_write_buffer_resp_msg {
	struct pmic_glink_hdr hdr;
	u32 message_id;
	int ret;
};

enum oplus_ap_write_message_id {
	AP_MESSAGE_WRITE_CALIB_TIME,
	AP_MESSAGE_WRITE_THREE_LEVEL_TERM_VOLT,
};

enum lcm_en_status {
	LCM_EN_DEAFULT = 1,
	LCM_EN_ENABLE,
	LCM_EN_DISABLE,
};

enum ship_mode_type {
	SHIP_MODE_PMIC,
	SHIP_MODE_PACK_SIDE,
};

typedef enum {
	DOUBLE_SERIES_WOUND_CELLS = 0,
	SINGLE_CELL,
	DOUBLE_PARALLEL_WOUND_CELLS,
} SCC_CELL_TYPE;

typedef enum {
	TI_GAUGE = 0,
	SW_GAUGE,
	UNKNOWN_GAUGE_TYPE,
} SCC_GAUGE_TYPE;

enum oplus_power_supply_type {
	POWER_SUPPLY_TYPE_USB_HVDCP = 13,		/* High Voltage DCP */
	POWER_SUPPLY_TYPE_USB_HVDCP_3,		/* Efficient High Voltage DCP */
	POWER_SUPPLY_TYPE_USB_HVDCP_3P5,	/* Efficient High Voltage DCP */
	POWER_SUPPLY_TYPE_USB_FLOAT,		/* Floating charger */
	POWER_SUPPLY_TYPE_USB_PD_SDP,		/* USB With PD Port*/
};

enum oplus_power_supply_usb_type {
	POWER_SUPPLY_USB_TYPE_PD_SDP = 17,		/* USB With PD Port*/
};

typedef enum {
	CHARGER_SUBTYPE_DEFAULT = 0,
	CHARGER_SUBTYPE_FASTCHG_VOOC,
	CHARGER_SUBTYPE_FASTCHG_SVOOC,
	CHARGER_SUBTYPE_PD,
	CHARGER_SUBTYPE_QC,
	CHARGER_SUBTYPE_PPS,
	CHARGER_SUBTYPE_UFCS,
	CHARGER_SUBTYPE_PE20
} OPLUS_CHARGER_SUBTYPE;

/* property ids */
enum battery_property_id {
	BATT_STATUS,
	BATT_HEALTH,
	BATT_PRESENT,
	BATT_CHG_TYPE,
	BATT_CAPACITY,
	BATT_SOH,
	BATT_VOLT_OCV,
	BATT_VOLT_NOW,
	BATT_VOLT_MAX,
	BATT_CURR_NOW,
	BATT_CHG_CTRL_LIM,
	BATT_CHG_CTRL_LIM_MAX,
	BATT_TEMP,
	BATT_TECHNOLOGY,
	BATT_CHG_COUNTER,
	BATT_CYCLE_COUNT,
	BATT_CHG_FULL_DESIGN,
	BATT_CHG_FULL,
	BATT_MODEL_NAME,
	BATT_TTF_AVG,
	BATT_TTE_AVG,
	BATT_RESISTANCE,
	BATT_POWER_NOW,
	BATT_POWER_AVG,
	BATT_CHG_EN,/* sjc add */
	BATT_SET_PDO,/* sjc add */
	BATT_SET_QC,/* sjc add */
	BATT_SET_SHIP_MODE,/*sjc add*/
	BATT_SET_COOL_DOWN,/*lzj add*/
	BATT_SET_MATCH_TEMP,/*lzj add*/
	BATT_BATTERY_AUTH,/*lzj add*/
	BATT_RTC_SOC,/*lzj add*/
	BATT_UEFI_INPUT_CURRENT,
	BATT_UEFI_PRE_CHG_CURRENT,
	BATT_UEFI_UEFI_CHG_EN,
	BATT_UEFI_LOAD_ADSP,
	BATT_UEFI_SET_VSYSTEM_MIN,
	BATT_SEND_CHG_STATUS,
	BATT_ADSP_GAUGE_INIT,
	BATT_UPDATE_SOC_SMOOTH_PARAM,
	BATT_BATTERY_HMAC,
	BATT_SET_BCC_CURRENT,
	BATT_ZY0603_CHECK_RC_SFR,
	BATT_ZY0603_SOFT_RESET,
	BATT_AFI_UPDATE_DONE,
	BATT_UI_SOC,
	BATT_AP_FASTCHG_ALLOW,
	BATT_SET_VOOC_CURVE_NUM,
	BATT_BAT_FULL_CURR_SET,
	BATT_DEEP_DISCHG_COUNT,
	BATT_DEEP_TERM_VOLT,
	BATT_SET_FIRST_USAGE_DATE,
	BATT_SET_UI_CYCLE_COUNT,
	BATT_SET_UI_SOH,
	BATT_SET_USED_FLAG,
	BATT_DEEP_DISCHG_LAST_CC,
	BATT_GET_UFCS_RUNNING_STATE,
	BATT_VOLT_MIN,
	BATT_SET_CHG_PATH,
	BATT_GET_CHG_PATH_STATUS,
	BATT_GET_CAR_C,
	BATT_SET_CAR_C_CLEAR,
	BATT_GET_VCT,
	BATT_SET_VCT,
	BATT_SET_BATT_FULL,
	BATT_SET_CUV_STATE,
	BATT_GET_CUV_STATE,
	BATT_ITERM_CHECK_STAT,
	BATT_ITERM_TIMEOUT,
	BATT_SET_TRUE_FCC,
	BATT_PROP_MAX,
};

enum usb_property_id {
	USB_ONLINE,
	USB_VOLT_NOW,
	USB_VOLT_MAX,
	USB_CURR_NOW,
	USB_CURR_MAX,
	USB_INPUT_CURR_LIMIT,
	USB_TYPE,
	USB_ADAP_TYPE,
	USB_MOISTURE_DET_EN,
	USB_MOISTURE_DET_STS,
	USB_TEMP,
	USB_REAL_TYPE,
	USB_TYPEC_COMPLIANT,
	USB_ADAP_SUBTYPE,
	USB_VBUS_COLLAPSE_STATUS,
	USB_VOOCPHY_STATUS,
	USB_VOOCPHY_ENABLE,
	USB_OTG_AP_ENABLE,
	USB_OTG_SWITCH,
	USB_POWER_SUPPLY_RELEASE_FIXED_FREQUENCE,
	USB_TYPEC_CC_ORIENTATION,
	USB_CID_STATUS,
	USB_TYPEC_MODE,
	USB_TYPEC_SINKONLY,
	USB_OTG_VBUS_REGULATOR_ENABLE,
	USB_VOOC_CHG_PARAM_INFO,
	USB_VOOC_FAST_CHG_TYPE,
	USB_DEBUG_REG,
	USB_VOOCPHY_RESET_AGAIN,
	USB_SUSPEND_PMIC,
	USB_OEM_MISC_CTL,
	USB_CCDETECT_HAPPENED,
	USB_GET_PPS_TYPE,
	USB_GET_PPS_STATUS,
	USB_SET_PPS_VOLT,
	USB_SET_PPS_CURR,
	USB_GET_PPS_MAX_CURR,
	USB_PPS_READ_VBAT0_VOLT,
	USB_PPS_CHECK_BTB_TEMP,
	USB_PPS_MOS_CTRL,
	USB_PPS_CP_MODE_INIT,
	USB_PPS_CHECK_AUTHENTICATE,
	USB_PPS_GET_AUTHENTICATE,
	USB_PPS_GET_CP_VBUS,
	USB_PPS_GET_CP_MASTER_IBUS,
	USB_PPS_GET_CP_SLAVE_IBUS,
	USB_PPS_MOS_SLAVE_CTRL,
	USB_PPS_GET_R_COOL_DOWN,
	USB_PPS_GET_DISCONNECT_STATUS,
	USB_PPS_VOOCPHY_ENABLE,
	USB_IN_STATUS,
	USB_GET_BATT_CURR,
	USB_PPS_FORCE_SVOOC,
	USB_SET_OVP_CFG,
	USB_SET_UFCS_START,
	USB_SET_UFCS_VOLT,
	USB_SET_UFCS_CURRENT,
	USB_GET_UFCS_STATUS,
	USB_GET_DEV_INFO_L,
	USB_GET_DEV_INFO_H,
	USB_SET_WD_TIME,
	USB_SET_EXIT,
	USB_GET_SRC_INFO_L,
	USB_GET_SRC_INFO_H,
	USB_OTG_BOOST_CURRENT,
	USB_SNS_STATUS,
	USB_SET_UFCS_SM_PERIOD,
	USB_SET_RERUN_AICL,
	USB_SET_AICL_VOL,
	USB_GET_AICL_VOL,
	USB_SET_PLC_STATUS,
	USB_GET_POWER_ROLE,
	USB_REVERSE_CHG_SET_VOLT,
	USB_REVERSE_CHG_SET_CURRENT,
	USB_RVS_HIGH_MODE_EN,
	USB_PROP_MAX,
};

enum wireless_property_id {
	WLS_ONLINE,
	WLS_VOLT_NOW,
	WLS_VOLT_MAX,
	WLS_CURR_NOW,
	WLS_CURR_MAX,
	WLS_TYPE,
	WLS_BOOST_EN,
	WLS_HBOOST_VMAX,
	WLS_INPUT_CURR_LIMIT,
	WLS_ADAP_TYPE,
	WLS_CONN_TEMP,
	WLS_BOOST_VOLT = 12,
	WLS_BOOST_AICL_ENABLE,
	WLS_BOOST_AICL_RERUN,
	WLS_BOOST_CURRENT,
	WLS_PROP_MAX,
};

typedef enum {
	NO_VOOCPHY = 0,
	ADSP_VOOCPHY,
	AP_SINGLE_CP_VOOCPHY,
	AP_DUAL_CP_VOOCPHY,
	INVALID_VOOCPHY,
} OPLUS_VOOCPHY_TYPE;

typedef enum {
	NO_VOOC = 0,
	VOOC,
	DUAL_BATT_50W,
	DUAL_BATT_65W,
	SINGLE_BATT_50W,
	VOOCPHY_33W = 5,
	VOOCPHY_60W,
	DUAL_BATT_80W,
	DUAL_BATT_100W = 8,
	DUAL_BATT_150W,
	POWER_BANK_66W = 12,
	POWER_BANK_67W = 13,
	POWER_BANK_120W = 14,
	POWER_BANK_44W = 15,
	DUAL_BATT_240W = 16,
	POWER_BANK_200W = 17,
	POWER_BANK_88W = 18,
	POWER_BANK_55W = 19,
	POWER_BANK_125W = 20,
	POWER_BANK_45W = 21,
	INVALID_VOOC_PROJECT,
} OPLUS_VOOC_PROJECT_TYPE;

enum {
	FASTCHG_CHARGER_TYPE_UNKOWN,
	PORTABLE_PIKAQIU_1 = 0x31,
	PORTABLE_PIKAQIU_2 = 0x32,
	PORTABLE_50W = 0x33,
	PORTABLE_20W_1 = 0X34,
	PORTABLE_20W_2 = 0x35,
	PORTABLE_20W_3 = 0x36,
};

enum {
	QTI_POWER_SUPPLY_USB_TYPE_HVDCP = 0x80,
	QTI_POWER_SUPPLY_USB_TYPE_HVDCP_3,
	QTI_POWER_SUPPLY_USB_TYPE_HVDCP_3P5,
};

enum OTG_SCHEME {
	OTG_SCHEME_CID,
	OTG_SCHEME_CCDETECT_GPIO,
	OTG_SCHEME_SWITCH,
	OTG_SCHEME_UNDEFINE,
};

enum OTG_BOOST_SOURCE {
	OTG_BOOST_SOURCE_PMIC,
	OTG_BOOST_SOURCE_EXTERNAL,
};

enum OEM_MISC_CTL_CMD {
	OEM_MISC_CTL_CMD_LCM_EN = 0,
	OEM_MISC_CTL_CMD_LCM_25K = 2,
	OEM_MISC_CTL_CMD_NCM_AUTO_MODE = 4,
	OEM_MISC_CTL_CMD_VPH_TRACK_HIGH = 6,
};

enum {
	PD_INACTIVE = 0,
	PD_ACTIVE,
	PD_PPS_ACTIVE,
};


#endif /* _OPLUS_CHARGER_H_ */
