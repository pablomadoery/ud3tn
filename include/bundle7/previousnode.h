// SPDX-License-Identifier: BSD-3-Clause OR Apache-2.0
#ifndef BUNDLE7_PREVIOUSNODE_H_INCLUDED
#define BUNDLE7_PREVIOUSNODE_H_INCLUDED

#include <stddef.h>
#include <stdint.h>

#ifndef BUNDLE7_TX_PRODUCE_PREVIOUS_NODE_BLOCK
#define BUNDLE7_TX_PRODUCE_PREVIOUS_NODE_BLOCK 0
#endif // BUNDLE7_TX_PRODUCE_PREVIOUS_NODE_BLOCK

/**
 * Generates the CBOR-encoded version of a Previous Node block and writes it
 * into the passed buffer. The buffer must be at least strlen(previous_node) + 1 + 4 bytes long.
 *
 * @param previous_node The node ID to be written to the Previous Node block.
 * @param buffer Output buffer
 * @param length Buffer length
 * @return Number of bytes written into buffer, zero on error
 */
size_t bundle7_previous_node_serialize(const char *previous_node, uint8_t *buffer, size_t length);

#endif // BUNDLE7_PREVIOUSNODE_H_INCLUDED
