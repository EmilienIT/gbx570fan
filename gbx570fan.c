// SPDX-License-Identifier: GPL-2.0-only
/*
 * Read-only monitoring for reviewed GIGABYTE X570 ACPI layouts.
 * SIO4 reads the low and high tachometer bytes via the firmware's locked
 * IndexField. Only read methods and locked ACPI fields. No PWM writes or I/O ports.
 * Channel labels follow the community IT87 SIV 0x40050607 AMD mapping.
 * See https://github.com/frankcrawford/it87/tree/894c4107d329563d8871cbab5709bc9b267e7711
 */
#include <linux/module.h>
#include <linux/acpi.h>
#include <linux/dmi.h>
#include <linux/hwmon.h>
#include <linux/hwmon-sysfs.h>
#include <linux/mutex.h>
#include <linux/slab.h>
#include "firmware.h"
#include "count.h"

static bool allow_untested;
module_param(allow_untested, bool, 0444);
MODULE_PARM_DESC(allow_untested, "Opt in to six reviewed experimental X570 firmware images");

static enum gb_model board;
static const char * const generic_headers[] = { "fan1", "fan2", "fan3", "fan4", "fan5" };

static DEFINE_MUTEX(gb_lock);
static struct device *monitor;
static struct acpi_device *parent;
static const char * const headers[] = {
	"CPU_FAN", "SYS_FAN1", "SYS_FAN2", "PCH_FAN", "CPU_OPT"
};

/* Reject ambiguous firmware. Never modify the ACPI table in place. */
static bool __init reviewed_table(void)
{
	struct acpi_table_header *tbl;
	unsigned int instance;
	bool found = false;
	acpi_status status;
	u8 *copy;

	for (instance = 1; instance <= 256; instance++) {
		status = acpi_get_table(ACPI_SIG_SSDT, instance, &tbl);
		if (status == AE_NOT_FOUND)
			return found;
		if (ACPI_FAILURE(status))
			return false;
		if (memcmp(tbl->oem_table_id, "GSWApp", 6)) {
			acpi_put_table(tbl);
			continue;
		}
		if (found || tbl->length < sizeof(*tbl) || tbl->length > GB_MAX_TABLE) {
			acpi_put_table(tbl);
			return false;
		}
		copy = kvmemdup(tbl, tbl->length, GFP_KERNEL);
		if (copy)
			found = gb_reviewed(copy, tbl->length, board);
		acpi_put_table(tbl);
		kvfree(copy);
		if (!found)
			return false;
	}
	return false;
}

/*
 * The indexed ACPI fields match IT8688E rev.1 registers. FCx3 is
 * the PWM byte, separate from the temperature source/control byte.
 * For channels 1..3 the firmware splits off bit 7 as FPx7.
 */
static const char * const duty_field[] = { "FC13", "FC23", "FC33", "FC43", "FC53" };
static const char * const mode_field[] = { "FP17", "FP27", "FP37", "FC47", "FC57" };
static const char * const max_field[] = { "FC12", "FC22", "FC32", "FC42", "FC52" };

static int gb_integer(const char *path, int argno, unsigned int max, long *value)
{
	union acpi_object arg = { .integer.type = ACPI_TYPE_INTEGER };
	struct acpi_object_list args = { .count = 1, .pointer = &arg };
	unsigned long long raw;
	acpi_status status;

	if (argno < -1 || argno >= 5)
		return -EINVAL;
	if (argno >= 0)
		arg.integer.value = argno;
	status = acpi_evaluate_integer(parent->handle, (acpi_string)path,
				       argno < 0 ? NULL : &args, &raw);
	if (ACPI_FAILURE(status) || raw > max)
		return -EIO;
	*value = raw;
	return 0;
}

static umode_t gb_visible(const void *data, enum hwmon_sensor_types type,
			  u32 attr, int channel)
{
	if (channel < 0 || channel >= ARRAY_SIZE(headers))
		return 0;
	if (type == hwmon_fan && (attr == hwmon_fan_input || attr == hwmon_fan_label))
		return 0444;
	if (type == hwmon_pwm && (attr == hwmon_pwm_input || attr == hwmon_pwm_enable))
		return 0444;
	return 0;
}

static int gb_label(struct device *dev, enum hwmon_sensor_types type,
		    u32 attr, int channel, const char **str)
{
	if (type != hwmon_fan || attr != hwmon_fan_label ||
	    !gb_visible(NULL, type, attr, channel))
		return -EOPNOTSUPP;
	*str = board == GB_UD ? headers[channel] : generic_headers[channel];
	return 0;
}

static int gb_read(struct device *dev, enum hwmon_sensor_types type,
		   u32 attr, int channel, long *val)
{
	long count, mode, duty;
	int err;

	if (!gb_visible(NULL, type, attr, channel))
		return -EOPNOTSUPP;
	guard(mutex)(&gb_lock);
	if (type == hwmon_fan && attr == hwmon_fan_input) {
		err = gb_integer("SIO4", channel, 65535, &count);
		return err ? err : gb_rpm(count, val);
	}
	if (type != hwmon_pwm)
		return -EOPNOTSUPP;
	err = gb_integer(duty_field[channel], -1, 255, &duty);
	if (err)
		return err;
	if (attr == hwmon_pwm_input) {
		*val = duty;
		return 0;
	}
	err = gb_integer(mode_field[channel], -1, channel < 3 ? 1 : 255, &mode);
	return err ? err : gb_control(channel, mode, duty, val);
}

/*
 * Standard hwmon curve attributes (millidegrees), read-only.
 * ACPI SIO7 and SIO5 return offsets 0 and 1 of each curve.
 * The third point is a named field at offset 2.
 */
static ssize_t point_show(struct device *dev, struct device_attribute *attr, char *buf)
{
	const struct sensor_device_attribute_2 *p = to_sensor_dev_attr_2(attr);
	unsigned int ch = p->nr;
	long byte, temp;
	int err;

	if (ch >= ARRAY_SIZE(headers))
		return -EINVAL;
	guard(mutex)(&gb_lock);
	switch (p->index) {
	case 1:
		err = gb_integer("SIO7", ch, 255, &byte);
		break;
	case 2:
		err = gb_integer("SIO5", ch, 255, &byte);
		break;
	case 3:
		err = gb_integer(max_field[ch], -1, 255, &byte);
		break;
	default:
		return -EINVAL;
	}
	if (!err)
		err = gb_temp(byte, &temp);
	return err ? err : sysfs_emit(buf, "%ld\n", temp);
}

static SENSOR_DEVICE_ATTR_2_RO(pwm1_auto_point1_temp, point, 0, 1);
static SENSOR_DEVICE_ATTR_2_RO(pwm1_auto_point2_temp, point, 0, 2);
static SENSOR_DEVICE_ATTR_2_RO(pwm1_auto_point3_temp, point, 0, 3);
static SENSOR_DEVICE_ATTR_2_RO(pwm2_auto_point1_temp, point, 1, 1);
static SENSOR_DEVICE_ATTR_2_RO(pwm2_auto_point2_temp, point, 1, 2);
static SENSOR_DEVICE_ATTR_2_RO(pwm2_auto_point3_temp, point, 1, 3);
static SENSOR_DEVICE_ATTR_2_RO(pwm3_auto_point1_temp, point, 2, 1);
static SENSOR_DEVICE_ATTR_2_RO(pwm3_auto_point2_temp, point, 2, 2);
static SENSOR_DEVICE_ATTR_2_RO(pwm3_auto_point3_temp, point, 2, 3);
static SENSOR_DEVICE_ATTR_2_RO(pwm4_auto_point1_temp, point, 3, 1);
static SENSOR_DEVICE_ATTR_2_RO(pwm4_auto_point2_temp, point, 3, 2);
static SENSOR_DEVICE_ATTR_2_RO(pwm4_auto_point3_temp, point, 3, 3);
static SENSOR_DEVICE_ATTR_2_RO(pwm5_auto_point1_temp, point, 4, 1);
static SENSOR_DEVICE_ATTR_2_RO(pwm5_auto_point2_temp, point, 4, 2);
static SENSOR_DEVICE_ATTR_2_RO(pwm5_auto_point3_temp, point, 4, 3);

static struct attribute *gb_attrs[] = {
	&sensor_dev_attr_pwm1_auto_point1_temp.dev_attr.attr,
	&sensor_dev_attr_pwm1_auto_point2_temp.dev_attr.attr,
	&sensor_dev_attr_pwm1_auto_point3_temp.dev_attr.attr,
	&sensor_dev_attr_pwm2_auto_point1_temp.dev_attr.attr,
	&sensor_dev_attr_pwm2_auto_point2_temp.dev_attr.attr,
	&sensor_dev_attr_pwm2_auto_point3_temp.dev_attr.attr,
	&sensor_dev_attr_pwm3_auto_point1_temp.dev_attr.attr,
	&sensor_dev_attr_pwm3_auto_point2_temp.dev_attr.attr,
	&sensor_dev_attr_pwm3_auto_point3_temp.dev_attr.attr,
	&sensor_dev_attr_pwm4_auto_point1_temp.dev_attr.attr,
	&sensor_dev_attr_pwm4_auto_point2_temp.dev_attr.attr,
	&sensor_dev_attr_pwm4_auto_point3_temp.dev_attr.attr,
	&sensor_dev_attr_pwm5_auto_point1_temp.dev_attr.attr,
	&sensor_dev_attr_pwm5_auto_point2_temp.dev_attr.attr,
	&sensor_dev_attr_pwm5_auto_point3_temp.dev_attr.attr,
	NULL
};
ATTRIBUTE_GROUPS(gb);

static const struct hwmon_ops gb_ops = {
	.is_visible = gb_visible,
	.read = gb_read,
	.read_string = gb_label,
};

#define PWM_ATTRS (HWMON_PWM_INPUT | HWMON_PWM_ENABLE)
#define RPM_ATTRS (HWMON_F_INPUT | HWMON_F_LABEL)
static const struct hwmon_channel_info * const gb_info[] = {
	HWMON_CHANNEL_INFO(fan, RPM_ATTRS, RPM_ATTRS, RPM_ATTRS, RPM_ATTRS, RPM_ATTRS),
	HWMON_CHANNEL_INFO(pwm, PWM_ATTRS, PWM_ATTRS, PWM_ATTRS, PWM_ATTRS, PWM_ATTRS), NULL
};

static const struct hwmon_chip_info gb_chip = {
	.ops = &gb_ops,
	.info = gb_info,
};

static bool __init gb_object(acpi_handle root, const char *name, bool method)
{
	acpi_object_type type;
	acpi_handle handle;

	if (ACPI_FAILURE(acpi_get_handle(root, (acpi_string)name, &handle)) ||
	    ACPI_FAILURE(acpi_get_type(handle, &type)))
		return false;
	if (method)
		return type == ACPI_TYPE_METHOD;
	return type == ACPI_TYPE_FIELD_UNIT || type == ACPI_TYPE_LOCAL_INDEX_FIELD;
}

static int __init gb_start(void)
{
	const char *product = dmi_get_system_info(DMI_BOARD_NAME);
	acpi_handle root;
	unsigned int i;

	board = gb_board(product, allow_untested);
	if (!dmi_match(DMI_BOARD_VENDOR, "Gigabyte Technology Co., Ltd.") ||
	    board == GB_UNKNOWN || !reviewed_table()) {
		pr_err("gbx570fan: board or firmware outside the reviewed layouts\n");
		return -ENODEV;
	}
	if (ACPI_FAILURE(acpi_get_handle(NULL, "\\GSA1", &root)) ||
	    !gb_object(root, "SIO4", true) || !gb_object(root, "SIO5", true) ||
	    !gb_object(root, "SIO7", true))
		return -ENODEV;
	for (i = 0; i < ARRAY_SIZE(headers); ++i) {
		if (!gb_object(root, duty_field[i], false) ||
		    !gb_object(root, mode_field[i], false) ||
		    !gb_object(root, max_field[i], false))
			return -ENODEV;
	}
	if (board != GB_UD)
		pr_warn("gbx570fan: %s is untested on hardware, verify fan numbering\n", product);
	parent = acpi_get_acpi_dev(root);
	if (!parent)
		return -ENODEV;
	monitor = hwmon_device_register_with_info(&parent->dev, "gbx570fan",
						  NULL, &gb_chip, gb_groups);
	if (IS_ERR(monitor)) {
		acpi_put_acpi_dev(parent);
		return PTR_ERR(monitor);
	}
	pr_info("gbx570fan: ACPI fan monitoring ready, read only\n");
	return 0;
}

static void __exit gb_stop(void)
{
	hwmon_device_unregister(monitor);
	acpi_put_acpi_dev(parent);
}

module_init(gb_start);
module_exit(gb_stop);
MODULE_DESCRIPTION("GIGABYTE X570 read-only ACPI fan monitoring");
MODULE_LICENSE("GPL");
MODULE_VERSION("0.3");
