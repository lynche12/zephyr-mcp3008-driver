# mcp3008-zephyr

Zephyr module providing a driver for the Microchip MCP3008 10-bit, 8-channel SPI ADC.

## Contents

- `zephyr/module.yml` - module manifest (`dts_root: .` exposes the binding)
- `dts/bindings/adc/microchip,mcp3008.yaml` - devicetree binding
- `drivers/adc/adc_mcp3008.c` - synchronous ADC driver (no thread); `adc_read` performs one SPI transfer per channel
- `drivers/adc/Kconfig.mcp3008` - `CONFIG_ADC_MCP3008`
- `CMakeLists.txt`, `Kconfig` - build integration

## Usage

Build the application with the module:

```
west build -b nucleo_l476rg application -- -DZEPHYR_EXTRA_MODULES=/home/eoin/stm32_project_zephyr/mcp3008-zephyr
```

In `prj.conf`:

```
CONFIG_ADC=y
CONFIG_SPI=y
CONFIG_GPIO=y
CONFIG_ADC_MCP3008=y
```

In the devicetree overlay (MCP3008 on SPI2, second chip-select):

```dts
&spi2 {
    cs-gpios = <&gpiob 11 GPIO_ACTIVE_LOW>,
               <&gpiob 12 GPIO_ACTIVE_LOW>;

    mcp3008: adc@1 {
        compatible = "microchip,mcp3008";
        reg = <1>;
        spi-max-frequency = <1000000>;
        #io-channel-cells = <1>;
        status = "okay";
    };
};
```

Read a channel with `adc_channel_setup()` and `adc_read()` using `DEVICE_DT_GET(DT_NODELABEL(mcp3008))`, with `resolution = 10`.

Supported: single-ended channels 0-7, `ADC_GAIN_1`, `ADC_REF_EXTERNAL0`, `ADC_ACQ_TIME_DEFAULT`. No async reads, no sequence options.
