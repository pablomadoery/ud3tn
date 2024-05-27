// SPDX-License-Identifier: BSD-3-Clause OR Apache-2.0
#ifndef CLA_SQLITE_H
#define CLA_SQLITE_H

#include "agents/storage/storage_agent.pb.h"

#include "cla/cla.h"

#include "ud3tn/bundle_processor.h"
#include "ud3tn/result.h"

#include <stddef.h>

#include <sqlite3.h>

// Length of the SQLiteAgent queue.
#ifndef CLA_SQLITE_AGENT_QUEUE_LENGTH
#define CLA_SQLITE_AGENT_QUEUE_LENGTH 10
#endif // CLA_SQLITE_AGENT_QUEUE_LENGTH

enum cla_sqlite_command_type {
	SQLITE_COMMAND_UNDEFINED,    /* 0x00 */
	SQLITE_COMMAND_STORAGE_CALL, /* 0x01 */
	SQLITE_COMMAND_FINALIZE,     /* 0x02 */
};

struct cla_sqlite_command {
	enum cla_sqlite_command_type type;
	StorageCall storage_call;
};


enum ud3tn_result sqlite_begin_exclusive_transaction_retry(sqlite3 *db);

enum ud3tn_result sqlite_end_transaction_retry(sqlite3 *db);

enum ud3tn_result sqlite_step_retry(sqlite3 *db, sqlite3_stmt *stmt);

const char *sqlite_name_get(void);

struct cla_config *sqlite_create(
	const char *const options[],
	const size_t option_count,
	const struct bundle_agent_interface *bundle_agent_interface
);

#endif /* CLA_SQLITE_H */
