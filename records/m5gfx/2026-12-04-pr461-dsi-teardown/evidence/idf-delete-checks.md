# IDF behavior checked for the conditional delete path

Public sources (read 2026-12-04):

- IDF v5.5.6 `esp_lcd_new_panel_dpi` / `dpi_panel_del`:
  https://github.com/espressif/esp-idf/blob/v5.5.6/components/esp_lcd/dsi/esp_lcd_panel_dpi.c
- IDF release/v6.0 `dpi_panel_del`:
  https://github.com/espressif/esp-idf/blob/release/v6.0/components/esp_lcd/dsi/esp_lcd_panel_dpi.c
- IDF release/v6.1 `dpi_panel_del` and `esp_lcd_dpi_panel_disable_dma2d`:
  https://github.com/espressif/esp-idf/blob/release/v6.1/components/esp_lcd/dsi/esp_lcd_panel_dpi.c
- `esp_lcd_panel_del` wrapper:
  https://github.com/espressif/esp-idf/blob/release/v6.1/components/esp_lcd/src/esp_lcd_panel_ops.c

## 5.5.6: the DSI bridge interrupt belongs to the DPI panel

`esp_lcd_new_panel_dpi()`:

```
ESP_GOTO_ON_ERROR(esp_intr_alloc(soc_mipi_dsi_signals[bus_id].brg_irq_id, isr_flags,
                                 mipi_dsi_bridge_isr_handler, dpi_panel,
                                 &dpi_panel->brg_intr), err, TAG,
                  "allocate DSI Bridge interrupt failed");
```

`dpi_panel_del()` frees it:

```
if (dpi_panel->brg_intr) {
    esp_intr_free(dpi_panel->brg_intr);
}
```

This is why a destroyed display that never deletes its DPI panel exhausts the
DSI_BRIDGE interrupt on the next `esp_lcd_new_panel_dpi()` even though the
`Bus_DSI` object is not freed.

## 6.0 / 6.1: delete refuses while the DMA2D copy handle is installed

Both branches contain:

```
// check if the panel is using DMA2D draw bitmap hook
if (dpi_panel->fbcpy_handle) {
    ESP_RETURN_ON_FALSE(false, ESP_ERR_INVALID_STATE, TAG,
        "please call `esp_lcd_dpi_panel_disable_dma2d()` before deleting the panel");
}
```

and `esp_lcd_panel_del()` returns the panel's `del()` result:

```
esp_err_t esp_lcd_panel_del(esp_lcd_panel_handle_t panel)
{
    ESP_RETURN_ON_FALSE(panel, ESP_ERR_INVALID_ARG, TAG, "invalid panel handle");
    return panel->del(panel);
}
```

So the PR's `disable_dma2d()` before `esp_lcd_panel_del()` and its
"delete result alone decides" rule match the IDF 6.x contract. The 5.5.6
`dpi_panel_del()` has no such refusal and always returns ESP_OK.

Not verified here: the 6.x runtime behavior itself (no IDF 6.x image was run).
