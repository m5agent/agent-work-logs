static int bq27220_battery_read_design_dt(struct bq27xxx_device_info *di,
					bool force, bool *found)
{
	int capacity_mah = -EINVAL;
	int design_voltage_mv = -EINVAL;
	int fixed_edv0_mv = -EINVAL;
	u64 capacity_nah = 0, energy_nwh = 0;
	u64 voltage_mv;
	u32 val;
	bool has_capacity = false, has_energy = false;
	bool external_ntc = device_property_read_bool(di->dev,
						      "ti,use-external-ntc");

	*found = false;
	bq27220_battery_clear_stuck_fcc(di);

	if (!device_property_read_u64(di->dev,
				      "ti,design-capacity-nanoamp-hours",
				      &capacity_nah)) {
		capacity_mah = bq27220_battery_nah_to_mah(di, capacity_nah);
		has_capacity = capacity_mah != -EINVAL;
	} else if (!device_property_read_u32(di->dev,
					     "ti,design-capacity-microamp-hours",
					     &val)) {
		capacity_nah = (u64)val * 1000;
		capacity_mah = bq27220_battery_nah_to_mah(di, capacity_nah);
		has_capacity = capacity_mah != -EINVAL;
	} else if (!device_property_read_u32(di->dev,
					     "charge-full-design-microamp-hours",
					     &val)) {
		capacity_nah = (u64)val * 1000;
		capacity_mah = bq27220_battery_nah_to_mah(di, capacity_nah);
		has_capacity = capacity_mah != -EINVAL;
	}

	/*
	 * Design Capacity is retained while the gauge remains powered.  When it
	 * already matches the board profile, do not enter CONFIG UPDATE: exiting
	 * that mode performs a soft reset and makes the gauge recalculate SOC.
	 * A failed read is treated conservatively and falls through to the normal
	 * initialization path.
	 */
	if (!force && has_capacity) {
		/* Design Capacity is a 16-bit register; read both bytes. */
		int current_capacity = bq27xxx_read(di, BQ27XXX_REG_DCAP, false);

		if (current_capacity >= 0 && current_capacity == capacity_mah) {
			dev_info(di->dev,
				 "bq27220 design capacity %d mAh already matches profile; "
				 "skip configuration reset\n", capacity_mah);
			*found = true;
			return 0;
		}
		if (current_capacity >= 0)
			dev_info(di->dev,
				 "bq27220 design capacity is %d mAh, profile requests %d mAh\n",
				 current_capacity, capacity_mah);
	}

	if (!device_property_read_u64(di->dev,
				      "ti,design-energy-nanowatt-hours",
				      &energy_nwh)) {
		has_energy = energy_nwh != 0;
	} else if (!device_property_read_u32(di->dev,
					     "ti,design-energy-microwatt-hours",
					     &val)) {
		energy_nwh = (u64)val * 1000;
		has_energy = energy_nwh != 0;
	} else if (!device_property_read_u32(di->dev,
					     "energy-full-design-microwatt-hours",
					     &val)) {
		energy_nwh = (u64)val * 1000;
		has_energy = energy_nwh != 0;
	}

	if (!device_property_read_u32(di->dev,
				      "ti,design-voltage-microvolt",
				      &val)) {
		design_voltage_mv = val / 1000;
		*found = true;
	} else if (!device_property_read_u32(di->dev,
					     "ti,design-voltage-millivolt",
					     &val)) {
		design_voltage_mv = val;
		*found = true;
	} else if (!device_property_read_u32(di->dev,
					     "voltage-max-design-microvolt",
					     &val)) {
		design_voltage_mv = val / 1000;
		*found = true;
	} else if (has_capacity && has_energy) {
		voltage_mv = div64_u64(energy_nwh * 1000 + capacity_nah / 2,
				       capacity_nah);
		if (voltage_mv <= 32767)
			design_voltage_mv = (int)voltage_mv;
		else
			dev_err(di->dev, "invalid bq27220 design energy %llu nWh\n",
				energy_nwh);
	}

	if (!device_property_read_u32(di->dev,
				      "voltage-min-design-microvolt",
				      &val)) {
		fixed_edv0_mv = val / 1000;
		*found = true;
	}

	*found = *found || capacity_mah != -EINVAL || design_voltage_mv != -EINVAL ||
		external_ntc;

	if (*found)
		return bq27220_battery_program_config(di, capacity_mah,
						     design_voltage_mv,
						     fixed_edv0_mv, external_ntc,
						     force);

	return 0;
}
