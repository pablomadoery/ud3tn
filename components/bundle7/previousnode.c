// SPDX-License-Identifier: BSD-3-Clause OR Apache-2.0
#include "bundle7/eid.h"
#include "bundle7/previousnode.h"

#include "ud3tn/common.h"
#include "ud3tn/eid.h"

#include "cbor.h"

size_t bundle7_previous_node_serialize(const char *previous_node, uint8_t *buffer, size_t length)
{
	ASSERT(validate_eid(previous_node) == UD3TN_OK);

	const int len = bundle7_eid_serialize(previous_node, buffer, length);

	if (len < 0)
		return 0;
	return (size_t)len;
}
