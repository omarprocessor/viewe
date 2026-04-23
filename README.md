# Screen Capability Examples

These examples uses plarformio to create ui for viewe.

## Examples

- `lvgl_ui_controls`: slider-based UI controls + LED toggle on GPIO6
- `lvgl_calculator`: touch calculator (add/subtract/multiply/divide, clear, clear entry, decimal)

## Build/Upload

From each example folder:

```bash
pio run -t upload
pio device monitor -b 115200
```
