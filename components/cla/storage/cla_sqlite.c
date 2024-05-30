// SPDX-License-Identifier: BSD-3-Clause OR Apache-2.0
#include "cla/cla.h"
#include "cla/storage/cla_sqlite.h"

#include "platform/hal_io.h"

#include "ud3tn/result.h"
#include "ud3tn/simplehtab.h"

#include <sqlite3.h>

#include <stddef.h>
#include <stdlib.h>
#include <stdint.h>

static const char *CLA_NAME = "sqlite";

struct sqlite_config {
	struct cla_config base;
};

static const char *sqlite_name_get(void)
{
	return CLA_NAME;
}


static enum ud3tn_result sqlite_launch(struct cla_config *const config)
{
	return UD3TN_OK;
}

static size_t sqlite_mbs_get(struct cla_config *const config)
{
	return SIZE_MAX;
}

static struct cla_tx_queue sqlite_get_tx_queue(
	struct cla_config *config,
	const char *eid,
	const char *cla_addr)
{
	return (struct cla_tx_queue){ NULL, NULL };
}

static enum ud3tn_result sqlite_start_scheduled_contact(
	struct cla_config *config,
	const char *eid,
	const char *cla_addr)
{
	return UD3TN_OK;
}

static enum ud3tn_result sqlite_end_scheduled_contact(
	struct cla_config *config,
	const char *eid,
	const char *cla_addr)
{
	return UD3TN_OK;
}

static void sqlite_begin_packet(
	struct cla_link *link,
	const struct bundle *const bundle,
	size_t length,
	char *cla_addr)
{ }


static void sqlite_end_packet(struct cla_link *link)
{ }

static void sqlite_send_packet_data(
	struct cla_link *link,
	const void *data,
	const size_t length)
{ }

static void sqlite_reset_parsers(struct cla_link *const link)
{ }


static size_t sqlite_forward_to_specific_parser(
	struct cla_link *const link,
	const uint8_t *const buffer,
	const size_t length)
{
	return 0;
}

static enum ud3tn_result cla_sqlite_read(
	struct cla_link *link,
	uint8_t *buffer,
	size_t length,
	size_t *bytes_read)
{
	return UD3TN_OK;
}

static void cla_sqlite_disconnect_handler(struct cla_link *link)
{ }

const struct cla_vtable sqlite_vtable = {
	.cla_name_get = sqlite_name_get,
	.cla_launch = sqlite_launch,
	.cla_mbs_get = sqlite_mbs_get,

	.cla_get_tx_queue = sqlite_get_tx_queue,
	.cla_start_scheduled_contact = sqlite_start_scheduled_contact,
	.cla_end_scheduled_contact = sqlite_end_scheduled_contact,

	.cla_begin_packet = sqlite_begin_packet,
	.cla_end_packet = sqlite_end_packet,
	.cla_send_packet_data = sqlite_send_packet_data,

	.cla_rx_task_reset_parsers = sqlite_reset_parsers,
	.cla_rx_task_forward_to_specific_parser =
		sqlite_forward_to_specific_parser,

	.cla_read = cla_sqlite_read,

	.cla_disconnect_handler = cla_sqlite_disconnect_handler,
};

static enum ud3tn_result sqlite_init(
	struct sqlite_config *config,
	const char *filename,
	const struct bundle_agent_interface *bundle_agent_interface)
{
	/* set base_config vtable */
	config->base.vtable = &sqlite_vtable;

	return UD3TN_OK;
}

struct cla_config *sqlite_create(
	const char *const options[],
	const size_t option_count,
	const struct bundle_agent_interface *bundle_agent_interface)
{
	if (option_count != 1) {
		LOG_ERROR("SQLite: Option has to be a file path.");
		return NULL;
	}

	struct sqlite_config *config = malloc(sizeof(struct sqlite_config));

	if (!config) {
		LOG_ERROR("SQLite: Memory allocation failed!");
		return NULL;
	}

	if (sqlite_init(config, options[0],
		bundle_agent_interface) != UD3TN_OK) {
		free(config);
		LOG_ERROR("SQLite: Initialization failed!");
		return NULL;
	}

	return &config->base;
}
