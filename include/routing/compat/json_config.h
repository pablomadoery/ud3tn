// SPDX-License-Identifier: AGPL-3.0-or-later
#ifndef JSON_CONFIG_H_INCLUDED
#define JSON_CONFIG_H_INCLUDED

#ifndef DISABLE_JSON

#include "routing/compat/router.h"

#include <stddef.h>

struct router_command *parse_json_command(const char *buf, size_t len);

#endif // DISABLE_JSON

#endif // JSON_CONFIG_H_INCLUDED
