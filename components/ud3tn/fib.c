// SPDX-License-Identifier: AGPL-3.0-or-later

#include "ud3tn/fib.h"
#include "ud3tn/simplehtab.h"
#include "ud3tn/common.h"

#include <stdbool.h>
#include <stdlib.h>
#include <string.h>

struct fib {
	struct htab_entrylist *node_htab_elem[FIB_NODE_HTAB_SLOT_COUNT];
	struct htab node_htab;
	struct htab_entrylist *cla_addr_htab_elem[FIB_CLA_ADDR_HTAB_SLOT_COUNT];
	struct htab cla_addr_htab;

	bool htab_initialized;
};

struct fib *fib_alloc(void)
{
	struct fib *fib = malloc(sizeof(struct fib));

	if (!fib)
		return NULL;
	htab_init(
		&fib->node_htab,
		FIB_NODE_HTAB_SLOT_COUNT,
		fib->node_htab_elem
	);
	htab_init(
		&fib->cla_addr_htab,
		FIB_CLA_ADDR_HTAB_SLOT_COUNT,
		fib->cla_addr_htab_elem
	);

	return fib;
}

static void free_fib_entry(struct fib_entry *const entry)
{
	// We ensure that the CLA address is copied inside the FIB entry, thus,
	// we can safely discard the const qualifier here. It is intended to
	// protect the CLA address inside the FIB entry from changes by other
	// components that deal with fib_entry data structures.
	free((void *)entry->cla_addr);
	free(entry);
}

void fib_free(struct fib *const fib)
{
	// Free all values inside the nested htab entrylists.
	for (int i = 0; i < FIB_NODE_HTAB_SLOT_COUNT; i++) {
		struct htab_entrylist *el = fib->node_htab_elem[i];

		while (el) {
			char *node_id = el->value;

			free(node_id);
			el = el->next;
		}
	}
	for (int i = 0; i < FIB_CLA_ADDR_HTAB_SLOT_COUNT; i++) {
		struct htab_entrylist *el = fib->cla_addr_htab_elem[i];

		while (el) {
			struct fib_entry *entry = el->value;

			free_fib_entry(entry);
			el = el->next;
		}
	}

	htab_trunc(&fib->node_htab);
	htab_trunc(&fib->cla_addr_htab);
	free(fib);
}

struct fib_entry *fib_lookup_node(struct fib *const fib,
				  const char *const node_id)
{
	const char *cla_addr = htab_get(&fib->node_htab, node_id);

	if (!cla_addr)
		return NULL;

	return fib_lookup_cla_addr(fib, cla_addr);
}

struct fib_entry *fib_lookup_cla_addr(struct fib *const fib,
				      const char *const cla_addr)
{
	return htab_get(&fib->cla_addr_htab, cla_addr);
}

struct fib_entry *fib_insert_link(struct fib *const fib,
				  const char *const cla_addr)
{
	struct fib_entry *entry = fib_lookup_cla_addr(fib, cla_addr);

	if (!entry) {
		entry = malloc(sizeof(struct fib_entry));
		if (!entry)
			return NULL;
		entry->cla_addr = strdup(cla_addr);
		if (!entry->cla_addr) {
			free(entry);
			return NULL;
		}
		entry->status = FIB_LINK_STATUS_UNSPECIFIED;
		entry->flags = FIB_LINK_FLAG_NONE;
		if (!htab_add(&fib->cla_addr_htab, cla_addr, entry)) {
			free_fib_entry(entry);
			return NULL;
		}
	}

	return entry;
}

struct fib_entry *fib_insert(struct fib *const fib,
			     const char *const node_id,
			     const char *const cla_addr)
{
	struct fib_entry *entry = fib_insert_link(fib, cla_addr);

	if (!entry)
		return NULL;

	// Override if a mapping node_id -> cla_addr exists!
	void *prev_value = NULL;
	char *cla_addr_dup = strdup(cla_addr);

	if (!cla_addr_dup)
		return NULL;

	struct htab_entrylist *htab_entry = htab_update(
		&fib->node_htab, node_id, cla_addr_dup, &prev_value);

	if (!htab_entry) {
		free(cla_addr_dup);
		return NULL;
	}
	if (prev_value)
		free(prev_value);

	return entry;
}

bool fib_remove_node(struct fib *const fib, const char *const node_id)
{
	char *cla_addr = htab_remove(&fib->node_htab, node_id);

	if (!cla_addr)
		return false;

	free(cla_addr);
	return true;
}

bool fib_remove_cla_addr(struct fib *const fib, const char *const cla_addr)
{
	struct fib_entry *entry = htab_remove(&fib->cla_addr_htab, cla_addr);

	if (!entry)
		return false;

	free_fib_entry(entry);
	return true;
}

void fib_foreach(struct fib *fib, fib_iter_fun *callback, void *context)
{
	struct htab_entrylist *const *const node_entries = fib->node_htab_elem;
	const size_t node_slots = fib->node_htab.slot_count;

	for (size_t i = 0; i < node_slots; i++) {
		const struct htab_entrylist *el = node_entries[i];

		while (el) {
			const char *cla_addr = el->value;
			const struct fib_entry *data = fib_lookup_cla_addr(
				fib,
				cla_addr
			);

			if (!data)
				continue;

			const bool rv = callback(context, el->key, data);

			if (!rv)
				return;
			el = el->next;
		}
	}
}
