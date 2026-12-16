/* SPDX-License-Identifier: GPL-2.0-only */
/* IT8688E 16-bit tachometer, divider 2, using standard 2-pulse fans. */
static int gb_rpm(unsigned long long count, long *rpm)
{
	if (count > 65535)
		return -EIO;
	if (!count)
		return -ENODATA;
	*rpm = count == 65535 ? 0 : 675000L / (long)count;
	return 0;
}

/* IT8688E rev.1. The first three fields contain the mode bit only. */
static int gb_control(int channel, long ctrl, long duty, long *val)
{
	if (channel < 0 || channel > 4 || duty < 0 || duty > 255 ||
	    ctrl < 0 || ctrl > (channel < 3 ? 1 : 255))
		return -EINVAL;
	if (ctrl & (channel < 3 ? 1 : 128))
		*val = 2;
	else
		*val = duty == 255 ? 0 : 1;
	return 0;
}

static int gb_temp(long reg, long *val)
{
	if (reg < 0 || reg > 255)
		return -EINVAL;
	*val = (reg > 127 ? reg - 256 : reg) * 1000;
	return 0;
}
