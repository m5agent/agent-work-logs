    // Piecewise-linear voltage-to-level estimate for a 1S 4.2 V Li-Po cell
    // (2S boards are divided by 2 above). Endpoints are 3300 mV (0%) and
    // 4100 mV (100%); the lower knee reflects the steep voltage drop below
    // 3.6 V, while the upper segment stays linear to avoid amplifying
    // load-induced voltage swings across the flat mid-range plateau.
    // Entries must be in strictly ascending order of mv.
    static constexpr struct { std::uint16_t mv; std::uint8_t pct; } table[] = {
      { 3300,   0 },
      { 3500,  10 },
      { 3600,  20 },
      { 4100, 100 },
    };
    static constexpr std::size_t table_last = (sizeof(table) / sizeof(table[0])) - 1;

    if (!(mv > static_cast<float>(table[0].mv))) { return table[0].pct; }
    if (mv >= static_cast<float>(table[table_last].mv)) { return table[table_last].pct; }

    const std::int32_t mv_int = static_cast<std::int32_t>(mv);
    for (std::size_t i = 0; i < table_last; ++i)
    {
      if (mv_int < static_cast<std::int32_t>(table[i + 1].mv))
      {
        const std::int32_t dm = mv_int - static_cast<std::int32_t>(table[i].mv);
        const std::int32_t span_mv = static_cast<std::int32_t>(table[i + 1].mv) - static_cast<std::int32_t>(table[i].mv);
        const std::int32_t span_pct = static_cast<std::int32_t>(table[i + 1].pct) - static_cast<std::int32_t>(table[i].pct);
        return static_cast<std::int32_t>(table[i].pct) + (dm * span_pct) / span_mv;
      }
    }
    return table[table_last].pct;
