zephyr_library()
zephyr_library_sources_ifdef(CONFIG_ADC_MCP3008 drivers/adc/adc_mcp3008.c)
