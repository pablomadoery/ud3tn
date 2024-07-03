// SPDX-License-Identifier: BSD-3-Clause OR Apache-2.0
#ifndef RTCOMPAT_ROUTER_AGENT_H_INCLUDED
#define RTCOMPAT_ROUTER_AGENT_H_INCLUDED

#include "ud3tn/bundle_processor.h"

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

// Default Agent IDs.
#ifndef AGENT_ID_CONFIG_DTN
#define AGENT_ID_CONFIG_DTN "config"
#endif // AGENT_ID_CONFIG_DTN
#ifndef AGENT_ID_CONFIG_IPN
#define AGENT_ID_CONFIG_IPN "9000"
#endif // AGENT_ID_CONFIG_IPN

int compat_router_agent_setup(
	const struct bundle_agent_interface *bundle_agent_interface,
	bool allow_remote_configuration,
	const char *aap2_admin_secret);

#endif // RTCOMPAT_ROUTER_AGENT_H_INCLUDED
