// SPDX-License-Identifier: Apache-2.0
#ifndef AAP2_UNIFIED_API_BACKEND_TYPES_H_INCLUDED
#define AAP2_UNIFIED_API_BACKEND_TYPES_H_INCLUDED

/** \file ud3tn_unified_api_backend_types.h
 *
 * \brief This file contains the ud3tn C API types
 *
 * \brief This file contains the functions that implement a C API on top of the
 * ud3tn AAP2. Destined to be moved to ud3tn official code.
 *
 * \copyright (c) 2024 Alma Mater Studiorum, University of Bologna.
 *
 * \par License
 *  Licensed under the Apache License, Version 2.0 (the "License");
 *  you may not use this file except in compliance with the License.
 *  You may obtain a copy of the License at
 *
 *	   http://www.apache.org/licenses/LICENSE-2.0
 *
 *  Unless required by applicable law or agreed to in writing, software
 *  distributed under the License is distributed on an "AS IS" BASIS,
 *  WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 *  See the License for the specific language governing permissions and
 *  limitations under the License.
 *
 * \author Fabio Colonna, fabio.colonna3@studio.unibo.it
 * \author Beatrice Barbieri, beatrice.barbieri7@studio.unibo.it
 */

#include "aap2/aap2.pb.h"

#include "ud3tn/bundle.h"

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

// NOTE: The timeout type is unsigned!
#define UD3TN_NO_TIMEOUT 0
#define UD3TN_TYPES_MAX_EID_LENGTH 256

// EXISTING UD3TN TYPES

/**
 * @note BB: ClientInfo contains all relevant information regarding a connection. The connections
 * are made to be bidirectional and thus require two separate sockets and input streams.
 */

typedef struct {
	struct aap2_client *input_client, *output_client;
} UD3TNClientInfo;

typedef UD3TNClientInfo *ud3tn_handle_t;

typedef struct {
	char uri[UD3TN_TYPES_MAX_EID_LENGTH];
} ud3tn_endpoint_id_t;

typedef uint64_t ud3tn_timeval_t;

// FColonna: added timestamp & seqno support through new types.
typedef struct {
	uint64_t time;
	uint64_t seqno;
} ud3tn_creation_timestamp_t;

/**
 * @note BB:
 * there's still several separate structs, one to represent the payload and
 * others for additional data
 * protocol_version has not been added because it's currently
 * not required anywhere
 */
typedef struct ud3tn_bundle_spec_t {
	enum bundle_proc_flags proc_flags;
	ud3tn_endpoint_id_t source;
	ud3tn_endpoint_id_t dest;
	ud3tn_creation_timestamp_t creation_ts;
	bool bdm_auth_validated;
} ud3tn_bundle_spec_t;

typedef struct ud3tn_bundle_payload_t {
	struct {
		uint32_t buf_len;
		char *buf_val;
	} buf;
	// Status report parsing is not implemented in the client. This will be set to NULL.
	void *status_report;
} ud3tn_bundle_payload_t;

/**
 * @note BB: this struct contains all information that a client may require to configure a
 * connection.
 * @note FW: See `aap2_client.c` and `aap2.proto` for documentation of the fields.
 */
typedef struct {
	ud3tn_endpoint_id_t endpoint;
	uint32_t flags;
	char *secret;
	bool is_subscriber;
	aap2_AuthType auth_type; // NOTE: handling not implemented at the moment
	int keepalive_seconds;
} ud3tn_reg_info_t;

typedef enum {
	UD3TN_SUCCESS,
	UD3TN_EINVAL,
	UD3TN_ECONNECT,
	UD3TN_ETIMEOUT,
	UD3TN_ESIZE,
	UD3TN_ENOTFOUND,
	UD3TN_EINTERNAL,
	UD3TN_EBUSY,
	UD3TN_ENOSPACE,
#ifndef UNIFIED_API_FUNCTION_WORKING_WHEN_AAP2
	UD3TN_ENOTIMPL,
#endif // UNIFIED_API_FUNCTION_WORKING_WHEN_AAP2

	/*
	 * FColonna: now the C interface propagates new errors to the upper layers,
	 * so I added them here. I also added them in the bp_ud3tn_error() function
	 * in the bp_ud3tn.c file, so that they can be converted to the respective
	 * Unified AP error types and propagated.
	 */
	UD3TN_ESEND,
	UD3TN_ERECV,
	UD3TN_EOPEN,
	UD3TN_EREG,
	UD3TN_ENULLPNTR
} ud3tn_error_t;

typedef enum {
	UD3TN_IPN_SCHEME = 0,
	UD3TN_DTN_SCHEME,
} ud3tn_scheme_t;

#endif // AAP2_UNIFIED_API_BACKEND_TYPES_H_INCLUDED
