static void bq27220_battery_clear_stuck_fcc(struct bq27xxx_device_info *di)
{
	int fcc = bq27xxx_read(di, BQ27XXX_REG_FCC, false);
	int rc = bq27xxx_read(di, BQ27XXX_REG_RC, false);

	if (fcc <= 32767 && rc <= 32767)
		return;

	dev_warn(di->dev, "bq27220 FCC 0x%04x RC 0x%04x invalid, resetting gauge\n",
		 fcc, rc);

	if (bq27xxx_battery_unseal(di) < 0)
		return;

	BQ27XXX_MSLEEP(50);

	if (bq27220_battery_mac_cmd(di, BQ27220_MAC_RESET) < 0)
		return;

	BQ27XXX_MSLEEP(2000);
}
