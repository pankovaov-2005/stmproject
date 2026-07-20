/**
 * @file spi_config.h
 * @brief Константы протокола SPI-обмена блобами данных.
 */
#ifndef SPI_CONFIG_H
#define SPI_CONFIG_H

#include <stdint.h>

/** Размер каждого блоба: 10 КБ. */
#define SPI_BLOB_SIZE       10240U

/** Размер одного SPI-кадра (блока) в байтах. */
#define SPI_BLOCK_SIZE      64U

/** Число блоков на один блоб: 10240 / 64 = 160. */
#define SPI_BLOCK_COUNT     (SPI_BLOB_SIZE / SPI_BLOCK_SIZE)

/** Master: 5 передач в секунду → период 200 мс. */
#define SPI_MASTER_PERIOD_MS  200U

/** Slave: 3 передачи в секунду → период 333 мс. */
#define SPI_SLAVE_PERIOD_MS   333U

/** Таймаут ожидания завершения DMA (мс). */
#define SPI_DMA_TIMEOUT_MS    100U

#endif /* SPI_CONFIG_H */
