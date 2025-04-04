// SPDX-License-Identifier: AGPL-3.0-or-later
#ifndef DISABLE_JSON
#include "routing/compat/json_config.h"
#include "routing/compat/node.h"
#include "routing/compat/router.h"

#include "platform/hal_io.h"

#include "ud3tn/eid.h"

#include "jansson.h"

struct router_command *parse_json_command(
	const char *const buf, const size_t len)
{
	// TODO
	// json_t *jp = json_loadb(buf, len, 0, NULL);
	return NULL;
}

#endif // DISABLE_JSON
