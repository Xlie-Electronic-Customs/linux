// SPDX-License-Identifier: GPL-2.0-only
// Copyright (c) 2026 FIXME
// Generated with linux-mdss-dsi-panel-driver-generator from vendor device tree:
//   Copyright (c) 2013, The Linux Foundation. All rights reserved. (FIXME)

#include <linux/backlight.h>
#include <linux/delay.h>
#include <linux/gpio/consumer.h>
#include <linux/mod_devicetable.h>
#include <linux/module.h>
#include <linux/regulator/consumer.h>

#include <video/mipi_display.h>

#include <drm/display/drm_dsc.h>
#include <drm/display/drm_dsc_helper.h>
#include <drm/drm_mipi_dsi.h>
#include <drm/drm_modes.h>
#include <drm/drm_panel.h>
#include <drm/drm_probe_helper.h>
#include <drm/drm_crtc.h>
#include <drm/drm_print.h>

struct panel_aa545_p_3_a0005_dsc {
	struct drm_panel panel;
	struct mipi_dsi_device *dsi;
	struct drm_dsc_config dsc;
	struct gpio_desc *reset_gpio;
	struct gpio_desc *vout_gpio;
	struct drm_connector *connector;
	struct drm_display_mode *current_mode;
	struct regulator_bulk_data *supplies;
};

struct panel_dsc_pps {
	u8 type;
	u8 null[5];
	struct drm_dsc_picture_parameter_set pps;
};

static inline
struct panel_aa545_p_3_a0005_dsc *to_panel_aa545_p_3_a0005_dsc(struct drm_panel *panel)
{
	return container_of_const(panel, struct panel_aa545_p_3_a0005_dsc, panel);
}

static const struct regulator_bulk_data panel_aa545_p_3_a0005_dsc_supplies[] = {
	{ .supply = "vddio" },
	{ .supply = "vci" },
};

static int panel_aa545_p_3_a0005_dsc_power_on(struct panel_aa545_p_3_a0005_dsc *ctx)
{
	int ret;

	ret = regulator_set_load(ctx->supplies[0].consumer, 220000);
	if (ret)
		return ret;

	ret = regulator_enable(ctx->supplies[0].consumer);
	if (ret)
		goto err_dis_vddio;
	usleep_range(3000, 3020);

	ret = regulator_set_load(ctx->supplies[1].consumer, 10000);
	if (ret)
		return ret;

	ret = regulator_set_voltage(ctx->supplies[1].consumer, 3200000, 3200000);
	if (ret)
		return ret;

	ret = regulator_enable(ctx->supplies[1].consumer);
	if (ret)
		goto err_dis_vci;
	msleep(15);

	gpiod_direction_output(ctx->vout_gpio, 1);

	return 0;

err_dis_vci:
	usleep_range(1000, 1010);
	regulator_set_load(ctx->supplies[1].consumer, 300);
	regulator_disable(ctx->supplies[1].consumer);

err_dis_vddio:
	msleep(30);
	regulator_set_load(ctx->supplies[0].consumer, 8000);
	regulator_disable(ctx->supplies[0].consumer);

	return ret;
}

static void panel_aa545_p_3_a0005_dsc_power_off(struct panel_aa545_p_3_a0005_dsc *ctx)
{
	usleep_range(1000, 1010);
	regulator_set_load(ctx->supplies[1].consumer, 300);
	regulator_disable(ctx->supplies[1].consumer);

	msleep(30);
	regulator_set_load(ctx->supplies[0].consumer, 8000);
	regulator_disable(ctx->supplies[0].consumer);

	gpiod_direction_output(ctx->vout_gpio, 0);
}

static void panel_aa545_p_3_a0005_dsc_reset(struct panel_aa545_p_3_a0005_dsc *ctx)
{
	gpiod_direction_output(ctx->reset_gpio, 1);
	usleep_range(10000, 10100);
	gpiod_set_value_cansleep(ctx->reset_gpio, 0);
	usleep_range(5000, 5100);
	gpiod_set_value_cansleep(ctx->reset_gpio, 1);
	msleep(30);
}

static void panel_aa545_p_3_a0005_dsc_set_pps(struct panel_aa545_p_3_a0005_dsc *ctx)
{
	struct panel_dsc_pps pps = { .type = 0x81 };

	drm_dsc_pps_payload_pack(&pps.pps, &ctx->dsc);
	mipi_dsi_dcs_write_buffer(ctx->dsi, &pps, sizeof(pps));
}

static int panel_aa545_p_3_a0005_dsc_enable(struct drm_panel *panel)
{
	struct panel_aa545_p_3_a0005_dsc *ctx = to_panel_aa545_p_3_a0005_dsc(panel);
	struct mipi_dsi_multi_context dsi_ctx = { .dsi = ctx->dsi };
	struct drm_display_mode *mode = &ctx->connector->state->crtc->state->mode;
	int vrefresh = drm_mode_vrefresh(mode);

	mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0xff, 0x08, 0x58, 0x02);
	mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0xf8, 0x01);
	mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0xff, 0x08, 0x58, 0x20);
	mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0xb3, 0x50);
	mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0xb5, 0x03);
	mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0xff, 0x08, 0x58, 0x06);
	mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0xd2, 0x01);
	mipi_dsi_dcs_write_seq_multi(&dsi_ctx, MIPI_DCS_READ_DDB_START, 0x00);
	mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0xff, 0x08, 0x58, 0x21);
	mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0xa4, 0x18);
	mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0xff, 0x08, 0x58, 0x08);
	mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0xc8, 0x62);
	mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0xff, 0x08, 0x58, 0x30);
	mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0xae, 0x00);
	mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0x80, 0x00);
	mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0xff, 0x08, 0x58, 0x07);
	mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0x8a, 0x01);
	mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0x8b, 0x11, 0xe0);
	panel_aa545_p_3_a0005_dsc_set_pps(ctx);
	mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0xff, 0x08, 0x58, 0x4f);
	mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0x80, 0x01);
	mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0x81, 0x02);
	mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0xff, 0x08, 0x58, 0x17);
	mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0xa0, 0x00);
	mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0xff, 0x08, 0x58, 0x02);
	mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0x81, 0x03);
	mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0xff, 0x08, 0x58, 0x06);
	mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0xc6, 0x01);
	mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0xff, 0x08, 0x58, 0x08);
	mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0xd2, 0x05);
	mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0xff, 0x08, 0x58, 0x00);
	mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0x51, 0x0d, 0xbb, 0x0d, 0xbb);
	mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0xff, 0x08, 0x58, 0x00);
	mipi_dsi_dcs_write_seq_multi(&dsi_ctx, MIPI_DCS_WRITE_CONTROL_DISPLAY,
				     0x20);
	mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0xff, 0x08, 0x58, 0x00);
	mipi_dsi_dcs_set_tear_on_multi(&dsi_ctx, MIPI_DSI_DCS_TEAR_MODE_VBLANK);
	mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0xff, 0x08, 0x58, 0x49);
	mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0xab, 0x93);
	mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0xff, 0x08, 0x58, 0x31);
	mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0xd0, 0x81);
	mipi_dsi_usleep_range(&dsi_ctx, 1000, 2000);
	mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0x80,
				     0xf0, 0xa0, 0x78, 0x50, 0x26, 0xda, 0xb0,
				     0x88, 0x60, 0xf0, 0x20, 0x0d, 0x0d, 0x06,
				     0xfa, 0xf3, 0xf3, 0xe0);
	mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0x81,
				     0xf0, 0x68, 0x4e, 0x34, 0x19, 0xe7, 0xcc,
				     0xb2, 0x98, 0xf0, 0x20, 0x0d, 0x0d, 0x02,
				     0xfe, 0xfc, 0xfc, 0xf5);
	mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0x82,
				     0xf0, 0x5a, 0x44, 0x2d, 0x16, 0xea, 0xd3,
				     0xbc, 0xa6, 0xf0, 0x20, 0x0d, 0x0d, 0x04,
				     0xfc, 0xf8, 0xf8, 0xec);
	mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0x83,
				     0xf0, 0x50, 0x3c, 0x28, 0x13, 0xed, 0xd8,
				     0xc4, 0xb0, 0xf0, 0x20, 0x0d, 0x03, 0x02,
				     0xfe, 0xfd, 0xf3, 0xe0);
	mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0x84,
				     0xf0, 0x50, 0x3c, 0x28, 0x13, 0xed, 0xd8,
				     0xc4, 0xb0, 0xf0, 0x20, 0x0d, 0x03, 0x02,
				     0xfe, 0xfd, 0xf3, 0xe0);
	mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0x85,
				     0xf0, 0x50, 0x3c, 0x28, 0x13, 0xed, 0xd8,
				     0xc4, 0xb0, 0xf0, 0x20, 0x0d, 0x03, 0x02,
				     0xfe, 0xfd, 0xf3, 0xe0);
	mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0x86,
				     0xf0, 0xa0, 0x78, 0x50, 0x26, 0xda, 0xb0,
				     0x88, 0x60, 0xf0, 0x20, 0x0d, 0x0d, 0x06,
				     0xfa, 0xf3, 0xf3, 0xe0);
	mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0x87,
				     0xf0, 0x68, 0x4e, 0x34, 0x19, 0xe7, 0xcc,
				     0xb2, 0x98, 0xf0, 0x20, 0x0d, 0x0d, 0x02,
				     0xfe, 0xfc, 0xfc, 0xf5);
	mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0x88,
				     0xf0, 0x5a, 0x44, 0x2d, 0x16, 0xea, 0xd3,
				     0xbc, 0xa6, 0xf0, 0x20, 0x0d, 0x0d, 0x04,
				     0xfc, 0xf8, 0xf8, 0xec);
	mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0x89,
				     0xf0, 0x50, 0x3c, 0x28, 0x13, 0xed, 0xd8,
				     0xc4, 0xb0, 0xf0, 0x20, 0x0d, 0x03, 0x02,
				     0xfe, 0xfd, 0xf3, 0xe0);
	mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0x8a,
				     0xf0, 0x50, 0x3c, 0x28, 0x13, 0xed, 0xd8,
				     0xc4, 0xb0, 0xf0, 0x20, 0x0d, 0x03, 0x02,
				     0xfe, 0xfd, 0xf3, 0xe0);
	mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0x8b,
				     0xf0, 0x50, 0x3c, 0x28, 0x13, 0xed, 0xd8,
				     0xc4, 0xb0, 0xf0, 0x20, 0x0d, 0x03, 0x02,
				     0xfe, 0xfd, 0xf3, 0xe0);
	mipi_dsi_usleep_range(&dsi_ctx, 1000, 2000);
	mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0xd0, 0x80);
	mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0xa0, 0xb3);
	mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0xff, 0x08, 0x58, 0x10);
	mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0x85, 0x04);
	mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0xff, 0x08, 0x58, 0x23);
	mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0xcc, 0x01);
	mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0xff, 0x08, 0x58, 0x69);
	mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0xb6,
				     0x44, 0x55, 0x44, 0x43, 0x43, 0x33);
	mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0xb7,
				     0x33, 0x44, 0x55, 0x54, 0x44, 0x44);
	mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0xb8,
				     0x23, 0x44, 0x55, 0x45, 0x44, 0x44);
	mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0xb9,
				     0x33, 0x44, 0x55, 0x43, 0x33, 0x33);
	mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0xba,
				     0x43, 0x55, 0x22, 0x32, 0x23, 0x43);
	mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0xbb,
				     0x55, 0x55, 0x55, 0x53, 0x22, 0x22);
	mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0xff, 0x08, 0x58, 0x6a);
	mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0x86,
				     0x44, 0x55, 0x44, 0x43, 0x43, 0x33);
	mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0x87,
				     0x33, 0x44, 0x55, 0x54, 0x44, 0x44);
	mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0x88,
				     0x23, 0x44, 0x55, 0x45, 0x44, 0x44);
	mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0x89,
				     0x33, 0x44, 0x55, 0x43, 0x33, 0x33);
	mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0x8a,
				     0x43, 0x55, 0x22, 0x32, 0x23, 0x43);
	mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0x8b,
				     0x55, 0x55, 0x55, 0x53, 0x22, 0x22);
	mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0xff, 0x08, 0x58, 0x6b);
	mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0xe6,
				     0x44, 0x55, 0x44, 0x43, 0x43, 0x33);
	mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0xe7,
				     0x33, 0x34, 0x55, 0x55, 0x55, 0x55);
	mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0xe8,
				     0x23, 0x44, 0x55, 0x45, 0x44, 0x44);
	mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0xe9,
				     0x33, 0x44, 0x55, 0x44, 0x44, 0x44);
	mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0xea,
				     0x43, 0x55, 0x22, 0x32, 0x23, 0x43);
	mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0xeb,
				     0x55, 0x44, 0x66, 0x65, 0x43, 0x33);
	mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0xff, 0x08, 0x58, 0x6c);
	mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0xb6,
				     0x44, 0x55, 0x44, 0x43, 0x43, 0x33);
	mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0xb7,
				     0x33, 0x34, 0x55, 0x55, 0x55, 0x55);
	mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0xb8,
				     0x23, 0x44, 0x55, 0x45, 0x44, 0x44);
	mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0xb9,
				     0x33, 0x44, 0x55, 0x44, 0x44, 0x44);
	mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0xba,
				     0x43, 0x55, 0x22, 0x32, 0x23, 0x43);
	mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0xbb,
				     0x55, 0x44, 0x66, 0x65, 0x43, 0x33);
	mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0xff, 0x08, 0x58, 0x23);
	mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0xcc, 0x00);
	mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0xff, 0x08, 0x58, 0x00);
	mipi_dsi_dcs_exit_sleep_mode_multi(&dsi_ctx);
	mipi_dsi_msleep(&dsi_ctx, 120);
	mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0xff, 0x08, 0x58, 0x00);
	mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0x5a, 0x00);
	mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0x5b, 0x00);
	mipi_dsi_dcs_write_seq_multi(&dsi_ctx, MIPI_DCS_SET_CABC_MIN_BRIGHTNESS,
				     0x01);
	if (vrefresh == 60)
		mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0x60, 0x01);
	else if (vrefresh == 90)
		mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0x60, 0x08);
	else if (vrefresh == 120)
		mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0x60, 0x02);
	mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0xff, 0x08, 0x58, 0x20);
	mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0xbd, 0x45);
	mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0xbe, 0x65);
	mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0xff, 0x08, 0x58, 0x02);
	mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0xa7, 0x00);
	if (vrefresh == 60)
		mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0xb0,
				     0x01, 0x00, 0x80, 0x00, 0x00, 0x10);
	else if (vrefresh == 90 || vrefresh == 120)
		mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0xb0,
				     0x00, 0x00, 0x80, 0x00, 0x00, 0x10);
	mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0xb6, 0x00);
	if (vrefresh == 60 || vrefresh == 90)
		mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0xb8, 0x00);
	else if (vrefresh == 120)
		mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0xb8, 0x03);
	mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0xff, 0x08, 0x58, 0x2d);
	mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0x80, 0x40);
	if (vrefresh == 60)
		mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0x84, 0x01);
	else if (vrefresh == 90)
		mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0x8b, 0x00);
	else if (vrefresh == 120)
		mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0x85, 0x00);
	mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0x93, 0x00);
	mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0x94, 0x00);
	mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0x95, 0x01);
	mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0x96, 0x0d);
	if (vrefresh != 120) {
		mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0x98, 0x00);
		mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0x99, 0xff);
		mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0x9a, 0xff);
		mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0x9b, 0xff);
	}
	mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0xa0, 0x00);
	mipi_dsi_dcs_write_seq_multi(&dsi_ctx, MIPI_DCS_READ_DDB_START, 0x00);
	mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0xeb, 0x00);
	mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0xff, 0x08, 0x58, 0x00);
	mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0xff, 0x08, 0x58, 0x53);
	mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0x83, 0x77);
	mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0x88,
				     0x10, 0x40, 0x80, 0xf0, 0x20, 0xf0, 0xff,
				     0xff, 0x04, 0x08, 0x18, 0x40, 0xff);
	mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0x93,
				     0x00, 0x10, 0x30, 0x30, 0x30, 0x50, 0x70,
				     0x70, 0x00, 0x00, 0x10, 0x30, 0x30, 0x30,
				     0x50, 0x70, 0x70, 0x00, 0x00, 0x10, 0x30,
				     0x30, 0x30, 0x50, 0x70, 0x70, 0x00);
	mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0x90,
				     0x00, 0x00, 0x00, 0x31, 0x31, 0x00, 0x31,
				     0x00, 0x20, 0x20, 0x30, 0x40, 0x00, 0x40,
				     0x00, 0x30, 0x58, 0x58, 0x86, 0x00, 0xb6,
				     0x00, 0x20, 0x58, 0x40, 0x77, 0x00, 0x97,
				     0x00, 0x20, 0x50, 0x4a, 0x72, 0x00, 0xb2,
				     0x00, 0x20, 0x60, 0x58, 0x77, 0x00, 0xb2,
				     0x00, 0x20, 0x70, 0xf0, 0xf0, 0x01, 0x2d,
				     0x00, 0x20, 0x80, 0x98, 0x90, 0x01, 0x00,
				     0x3f, 0x00, 0x20, 0xff, 0xff, 0x03, 0xff);
	mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0xff, 0x08, 0x58, 0x00);
	mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0x29, 0x00);

	return dsi_ctx.accum_err;
}

static int panel_aa545_p_3_a0005_dsc_disable(struct drm_panel *panel)
{
	struct panel_aa545_p_3_a0005_dsc *ctx = to_panel_aa545_p_3_a0005_dsc(panel);
	struct mipi_dsi_multi_context dsi_ctx = { .dsi = ctx->dsi };

	ctx->dsi->mode_flags &= ~MIPI_DSI_MODE_LPM;

	mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0xff, 0x08, 0x58, 0x00);
	mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0x28, 0x00);
	mipi_dsi_msleep(&dsi_ctx, 20);
	mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0x10, 0x00);
	mipi_dsi_msleep(&dsi_ctx, 120);
	mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0xff, 0x08, 0x58, 0x63);
	mipi_dsi_dcs_write_seq_multi(&dsi_ctx, MIPI_DCS_READ_PPS_START, 0x40);
	mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0x96,
				     0xff, 0x61, 0xff, 0xff, 0xff, 0xff, 0xff,
				     0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff,
				     0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff,
				     0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff,
				     0xff, 0xff);

	return dsi_ctx.accum_err;
}

static int panel_aa545_p_3_a0005_dsc_prepare(struct drm_panel *panel)
{
	struct panel_aa545_p_3_a0005_dsc *ctx = to_panel_aa545_p_3_a0005_dsc(panel);
	struct device *dev = &ctx->dsi->dev;
	int ret;

	ret = panel_aa545_p_3_a0005_dsc_power_on(ctx);
	if (ret) {
		dev_err(dev, "Failed to power on panel: %d\n", ret);
		return ret;
	}

	usleep_range(2000, 2100);
	panel_aa545_p_3_a0005_dsc_reset(ctx);

	return 0;
}

static int panel_aa545_p_3_a0005_dsc_unprepare(struct drm_panel *panel)
{
	struct panel_aa545_p_3_a0005_dsc *ctx = to_panel_aa545_p_3_a0005_dsc(panel);

	gpiod_set_value_cansleep(ctx->reset_gpio, 0);

	panel_aa545_p_3_a0005_dsc_power_off(ctx);

	return 0;
}

static const struct drm_display_mode panel_aa545_p_3_a0005_dsc_modes[] = {
	{ /* WQHD 60Hz mode */
		.clock = (1440 + 64 + 8 + 50) * (3168 + 16 + 4 + 12) * 60 / 1000,
		.hdisplay = 1440,
		.hsync_start = 1440 + 64,
		.hsync_end = 1440 + 64 + 8,
		.htotal = 1440 + 64 + 8 + 50,
		.vdisplay = 3168,
		.vsync_start = 3168 + 16,
		.vsync_end = 3168 + 16 + 4,
		.vtotal = 3168 + 16 + 4 + 12,
		.type = DRM_MODE_TYPE_DRIVER,
	},
	{ /* WQHD 90Hz mode */
		.clock = (1440 + 64 + 8 + 50) * (3168 + 16 + 4 + 12) * 90 / 1000,
		.hdisplay = 1440,
		.hsync_start = 1440 + 64,
		.hsync_end = 1440 + 64 + 8,
		.htotal = 1440 + 64 + 8 + 50,
		.vdisplay = 3168,
		.vsync_start = 3168 + 16,
		.vsync_end = 3168 + 16 + 4,
		.vtotal = 3168 + 16 + 4 + 12,
		.type = DRM_MODE_TYPE_DRIVER,
	},
	{ /* WQHD 120Hz mode */
		.clock = (1440 + 64 + 8 + 50) * (3168 + 16 + 4 + 12) * 120 / 1000,
		.hdisplay = 1440,
		.hsync_start = 1440 + 64,
		.hsync_end = 1440 + 64 + 8,
		.htotal = 1440 + 64 + 8 + 50,
		.vdisplay = 3168,
		.vsync_start = 3168 + 16,
		.vsync_end = 3168 + 16 + 4,
		.vtotal = 3168 + 16 + 4 + 12,
		.type = DRM_MODE_TYPE_DRIVER | DRM_MODE_TYPE_PREFERRED,
	},
};

static int panel_aa545_p_3_a0005_dsc_get_modes(struct drm_panel *panel,
					       struct drm_connector *connector)
{
	struct panel_aa545_p_3_a0005_dsc *ctx = to_panel_aa545_p_3_a0005_dsc(panel);
	struct drm_device *dev = connector->dev;
	struct drm_display_mode *mode;
	const struct drm_display_mode *fixed_mode;
	struct drm_display_info info = {
		.width_mm = 71,
		.height_mm = 158,
		.panel_type = DRM_MODE_PANEL_TYPE_OLED,
	};

	ctx->connector = connector;
	connector->display_info = info;

	int count = 0;

	for (int i = 0; i < ARRAY_SIZE(panel_aa545_p_3_a0005_dsc_modes); i++) {
		fixed_mode = &panel_aa545_p_3_a0005_dsc_modes[i];

		mode = drm_mode_duplicate(dev, fixed_mode);
		if (mode) {
			drm_mode_set_name(mode);
			drm_mode_probed_add(connector, mode);

			count += 1;
		} else
			drm_err(dev, "Failed to duplicate mode " DRM_MODE_FMT "\n",
				DRM_MODE_ARG(fixed_mode));
	}

	return count;
}

static const struct drm_panel_funcs panel_aa545_p_3_a0005_dsc_panel_funcs = {
	.prepare = panel_aa545_p_3_a0005_dsc_prepare,
	.enable = panel_aa545_p_3_a0005_dsc_enable,
	.disable = panel_aa545_p_3_a0005_dsc_disable,
	.unprepare = panel_aa545_p_3_a0005_dsc_unprepare,
	.get_modes = panel_aa545_p_3_a0005_dsc_get_modes,
};

static int panel_aa545_p_3_a0005_dsc_bl_update_status(struct backlight_device *bl)
{
	struct mipi_dsi_device *dsi = bl_get_data(bl);
	u16 brightness = backlight_get_brightness(bl);
	int ret;

	dsi->mode_flags &= ~MIPI_DSI_MODE_LPM;

	ret = mipi_dsi_dcs_set_display_brightness_large(dsi, brightness);
	if (ret < 0)
		return ret;

	dsi->mode_flags |= MIPI_DSI_MODE_LPM;

	return 0;
}

// TODO: Check if /sys/class/backlight/.../actual_brightness actually returns
// correct values. If not, remove this function.
static int panel_aa545_p_3_a0005_dsc_bl_get_brightness(struct backlight_device *bl)
{
	struct mipi_dsi_device *dsi = bl_get_data(bl);
	u16 brightness;
	int ret;

	dsi->mode_flags &= ~MIPI_DSI_MODE_LPM;

	ret = mipi_dsi_dcs_get_display_brightness_large(dsi, &brightness);
	if (ret < 0)
		return ret;

	dsi->mode_flags |= MIPI_DSI_MODE_LPM;

	return brightness;
}

static const struct backlight_ops panel_aa545_p_3_a0005_dsc_bl_ops = {
	.update_status = panel_aa545_p_3_a0005_dsc_bl_update_status,
	.get_brightness = panel_aa545_p_3_a0005_dsc_bl_get_brightness,
};

static struct backlight_device *
panel_aa545_p_3_a0005_dsc_create_backlight(struct mipi_dsi_device *dsi)
{
	struct device *dev = &dsi->dev;
	const struct backlight_properties props = {
		.type = BACKLIGHT_RAW,
		.brightness = 1433,
		.max_brightness = 4094,
	};

	return devm_backlight_device_register(dev, dev_name(dev), dev, dsi,
					      &panel_aa545_p_3_a0005_dsc_bl_ops, &props);
}

static int panel_aa545_p_3_a0005_dsc_probe(struct mipi_dsi_device *dsi)
{
	struct device *dev = &dsi->dev;
	struct panel_aa545_p_3_a0005_dsc *ctx;
	int ret;

	ctx = devm_drm_panel_alloc(dev, struct panel_aa545_p_3_a0005_dsc, panel,
				   &panel_aa545_p_3_a0005_dsc_panel_funcs,
				   DRM_MODE_CONNECTOR_DSI);
	if (IS_ERR(ctx))
		return PTR_ERR(ctx);

	ctx->reset_gpio = devm_gpiod_get(dev, "reset", GPIOD_OUT_LOW);
	if (IS_ERR(ctx->reset_gpio))
		return dev_err_probe(dev, PTR_ERR(ctx->reset_gpio),
				     "Failed to get reset-gpios\n");

	ctx->vout_gpio = devm_gpiod_get(dev, "vout", GPIOD_OUT_LOW);
	if (IS_ERR(ctx->vout_gpio))
		return dev_err_probe(dev, PTR_ERR(ctx->vout_gpio),
				     "Failed to get vout-gpios\n");

	ret = devm_regulator_bulk_get_const(dev,
					    ARRAY_SIZE(panel_aa545_p_3_a0005_dsc_supplies),
					    panel_aa545_p_3_a0005_dsc_supplies,
					    &ctx->supplies);
	if (ret)
		return dev_err_probe(dev, ret, "Failed to get panel supplies\n");

	ctx->dsi = dsi;
	mipi_dsi_set_drvdata(dsi, ctx);

	dsi->lanes = 4;
	dsi->format = MIPI_DSI_FMT_RGB888;
	dsi->mode_flags = MIPI_DSI_MODE_VIDEO_BURST |
			  MIPI_DSI_MODE_NO_EOT_PACKET |
			  MIPI_DSI_CLOCK_NON_CONTINUOUS |
			  MIPI_DSI_MODE_DSC_ALL_SLICES_IN_PKT |
			  MIPI_DSI_MODE_LPM;

	ctx->panel.prepare_prev_first = true;

	ctx->panel.backlight = panel_aa545_p_3_a0005_dsc_create_backlight(dsi);
	if (IS_ERR(ctx->panel.backlight))
		return dev_err_probe(dev, PTR_ERR(ctx->panel.backlight),
				     "Failed to create backlight\n");

	drm_panel_add(&ctx->panel);

	/* This panel only supports DSC; unconditionally enable it */
	dsi->dsc = &ctx->dsc;

	ctx->dsc.dsc_version_major = 1;
	ctx->dsc.dsc_version_minor = 1;


	ctx->dsc.slice_height = 22;
	ctx->dsc.slice_width = 720;
	/*
	 * TODO: hdisplay should be read from the selected mode once
	 * it is passed back to drm_panel (in prepare?)
	 */
	WARN_ON(1440 % ctx->dsc.slice_width);
	ctx->dsc.slice_count = 2;
	ctx->dsc.bits_per_component = 10;
	ctx->dsc.bits_per_pixel = 8 << 4; /* 4 fractional bits */
	ctx->dsc.block_pred_enable = true;

	ctx->dsc.first_line_bpg_offset = 15;
	ctx->dsc.nsl_bpg_offset = (2048 * (DIV_ROUND_UP(ctx->dsc.second_line_bpg_offset,
				(ctx->dsc.slice_height - 1))));


	ret = mipi_dsi_attach(dsi);
	if (ret < 0) {
		drm_panel_remove(&ctx->panel);
		return dev_err_probe(dev, ret, "Failed to attach to DSI host\n");
	}

	return 0;
}

static void panel_aa545_p_3_a0005_dsc_remove(struct mipi_dsi_device *dsi)
{
	struct panel_aa545_p_3_a0005_dsc *ctx = mipi_dsi_get_drvdata(dsi);
	int ret;

	ret = mipi_dsi_detach(dsi);
	if (ret < 0)
		dev_err(&dsi->dev, "Failed to detach from DSI host: %d\n", ret);

	drm_panel_remove(&ctx->panel);
}

static const struct of_device_id panel_aa545_p_3_a0005_dsc_of_match[] = {
	{ .compatible = "samsung,aa545" }, // FIXME
	{ /* sentinel */ }
};
MODULE_DEVICE_TABLE(of, panel_aa545_p_3_a0005_dsc_of_match);

static struct mipi_dsi_driver panel_aa545_p_3_a0005_dsc_driver = {
	.probe = panel_aa545_p_3_a0005_dsc_probe,
	.remove = panel_aa545_p_3_a0005_dsc_remove,
	.driver = {
		.name = "panel-samsung-aa545",
		.of_match_table = panel_aa545_p_3_a0005_dsc_of_match,
	},
};
module_mipi_dsi_driver(panel_aa545_p_3_a0005_dsc_driver);

MODULE_AUTHOR("linux-mdss-dsi-panel-driver-generator <fix@me>"); // FIXME
MODULE_DESCRIPTION("DRM driver for AA545 P 3 A0005 dsc cmd mode panel");
MODULE_LICENSE("GPL");
