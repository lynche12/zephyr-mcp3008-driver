/*
 * MCP3008 10-bit, 8-channel SPI ADC driver
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#define DT_DRV_COMPAT microchip_mcp3008

#include <zephyr/drivers/adc.h>
#include <zephyr/drivers/spi.h>
#include <zephyr/sys/util.h>

#define MCP3008_RESOLUTION 10U
#define MCP3008_CHANNELS   8U

struct mcp3008_config {
	struct spi_dt_spec bus;
};

static int mcp3008_channel_setup(const struct device *dev,
				 const struct adc_channel_cfg *cfg)
{
	ARG_UNUSED(dev);

	if (cfg->channel_id >= MCP3008_CHANNELS) {
		return -EINVAL;
	}
	if (cfg->gain != ADC_GAIN_1 || cfg->reference != ADC_REF_EXTERNAL0 ||
	    cfg->acquisition_time != ADC_ACQ_TIME_DEFAULT || cfg->differential) {
		return -ENOTSUP;
	}
	return 0;
}

/* One single-ended conversion: start bit, SGL=1 and channel in D2..D0, dummy byte */
static int mcp3008_read_channel(const struct device *dev, uint8_t channel,
				uint16_t *result)
{
	const struct mcp3008_config *config = dev->config;
	uint8_t tx[3] = {0x01, (uint8_t)(0x80 | (channel << 4)), 0x00};
	uint8_t rx[3] = {0};
	const struct spi_buf tx_buf = {.buf = tx, .len = sizeof(tx)};
	const struct spi_buf rx_buf = {.buf = rx, .len = sizeof(rx)};
	const struct spi_buf_set tx_set = {.buffers = &tx_buf, .count = 1};
	const struct spi_buf_set rx_set = {.buffers = &rx_buf, .count = 1};
	int err;

	err = spi_transceive_dt(&config->bus, &tx_set, &rx_set);
	if (err < 0) {
		return err;
	}

	/* Bits 9:8 are in rx[1] bits 1:0, bits 7:0 in rx[2] */
	*result = (uint16_t)(((rx[1] & 0x03U) << 8) | rx[2]);
	return 0;
}

static int mcp3008_read(const struct device *dev,
			const struct adc_sequence *sequence)
{
	uint16_t *out = sequence->buffer;
	size_t needed;
	int err;

	if (sequence->resolution != MCP3008_RESOLUTION || sequence->options != NULL) {
		return -ENOTSUP;
	}
	if (sequence->channels == 0 || (sequence->channels & ~BIT_MASK(MCP3008_CHANNELS))) {
		return -EINVAL;
	}
	needed = POPCOUNT(sequence->channels) * sizeof(uint16_t);
	if (sequence->buffer_size < needed) {
		return -ENOMEM;
	}

	/* Channels are converted in ascending order, one result per channel */
	for (uint8_t ch = 0; ch < MCP3008_CHANNELS; ch++) {
		if (!(sequence->channels & BIT(ch))) {
			continue;
		}
		err = mcp3008_read_channel(dev, ch, out++);
		if (err < 0) {
			return err;
		}
	}
	return 0;
}

static int mcp3008_init(const struct device *dev)
{
	const struct mcp3008_config *config = dev->config;

	if (!spi_is_ready_dt(&config->bus)) {
		return -ENODEV;
	}
	return 0;
}

static DEVICE_API(adc, mcp3008_adc_api) = {
	.channel_setup = mcp3008_channel_setup,
	.read = mcp3008_read,
};

#define MCP3008_DEVICE(n)                                                  \
	static const struct mcp3008_config mcp3008_config_##n = {          \
		.bus = SPI_DT_SPEC_INST_GET(n,                             \
			SPI_OP_MODE_CONTROLLER | SPI_TRANSFER_MSB |        \
			SPI_WORD_SET(8)),                                  \
	};                                                                 \
	DEVICE_DT_INST_DEFINE(n, mcp3008_init, NULL, NULL,                 \
			      &mcp3008_config_##n, POST_KERNEL,            \
			      CONFIG_ADC_INIT_PRIORITY, &mcp3008_adc_api);

DT_INST_FOREACH_STATUS_OKAY(MCP3008_DEVICE)
