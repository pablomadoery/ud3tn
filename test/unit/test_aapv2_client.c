// SPDX-License-Identifier: BSD-3-Clause OR Apache-2.0
#include "aap2/aap2_client.h"
#include "aap2/aap2_unified_api_backend.h"

#include "testud3tn_unity.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

TEST_GROUP(aapv2_client);

TEST_SETUP(aapv2_client)
{
}

TEST_TEAR_DOWN(aapv2_client)
{
}

static void assert_and_free_str_eq(const char *expected, char *got)
{
	TEST_ASSERT_NOT_NULL(got);
	TEST_ASSERT_EQUAL_STRING(expected, got);
	free(got);
}

TEST(aapv2_client, aap2_client_get_eid_for_agent)
{
	// Valid DTN
	assert_and_free_str_eq(
		"dtn://node/svc",
		aap2_client_get_eid_for_agent("dtn://node/", "svc")
	);
	assert_and_free_str_eq(
		"dtn://node/svc",
		aap2_client_get_eid_for_agent("dtn://node", "svc")
	);
	// We tolerate the node ID to be sth. else than the admin. endpoint (also valid node ID!).
	assert_and_free_str_eq(
		"dtn://node/svc",
		aap2_client_get_eid_for_agent("dtn://node/xyz", "svc")
	);

	// Valid IPN
	assert_and_free_str_eq("ipn:42.7", aap2_client_get_eid_for_agent("ipn:42.0", "7"));
	// We tolerate the node ID to be sth. else than the admin. endpoint (also valid node ID!).
	assert_and_free_str_eq("ipn:5.11", aap2_client_get_eid_for_agent("ipn:5.9", "11"));

	// Invalid / Edge Cases
	TEST_ASSERT_NULL(aap2_client_get_eid_for_agent(NULL, "svc"));
	TEST_ASSERT_NULL(aap2_client_get_eid_for_agent("dtn://node/", NULL));
	TEST_ASSERT_NULL(aap2_client_get_eid_for_agent("dtn:none", "svc"));
	TEST_ASSERT_NULL(aap2_client_get_eid_for_agent("dtn://node/~group", "svc"));
	TEST_ASSERT_NULL(aap2_client_get_eid_for_agent("dtn://node/", "bad agent"));
	TEST_ASSERT_NULL(aap2_client_get_eid_for_agent("ipn:12.0", ""));
	TEST_ASSERT_NULL(aap2_client_get_eid_for_agent("ipn:12.0", "abc"));
}

// --- TESTS FOR UNIFIED API BACKEND ---

static char *mk_filled(size_t n, char c)
{
	char *p = (char *)malloc(n + 1);

	TEST_ASSERT_NOT_NULL(p);
	memset(p, c, n);
	p[n] = '\0';

	return p;
}

static void assert_zero_tail(const char *buf, size_t written, size_t total)
{
	for (size_t i = written; i < total; ++i)
		TEST_ASSERT_EQUAL_UINT8(0, (uint8_t)buf[i]);
}

TEST(aapv2_client, aap2_uapi_ud3tn_copy_eid)
{
	// Success + zeroed tail
	ud3tn_endpoint_id_t src, dst;

	memset(&src, 0, sizeof(src));
	memset(&dst, 0xCC, sizeof(dst));

	const char *const s = "dtn://node/service";
	int n = snprintf(src.uri, sizeof(src.uri), "%s", s);

	TEST_ASSERT_EQUAL_INT(strlen(s), n);

	const ud3tn_error_t rv = ud3tn_copy_eid(&dst, &src);

	TEST_ASSERT_EQUAL(UD3TN_SUCCESS, rv);
	TEST_ASSERT_EQUAL_STRING(s, dst.uri);
	assert_zero_tail(dst.uri, (size_t)n, sizeof(dst.uri));

	// NULL params
	TEST_ASSERT_EQUAL(UD3TN_EINVAL, ud3tn_copy_eid(NULL, &src));
	TEST_ASSERT_EQUAL(UD3TN_EINVAL, ud3tn_copy_eid(&dst, NULL));
}

TEST(aapv2_client, aap2_uapi_ud3tn_parse_eid_string)
{
	// Success + zeroed tail
	ud3tn_endpoint_id_t out;

	memset(&out, 0xEE, sizeof(out));

	const char *const s = "ipn:42.0";
	ud3tn_error_t rv = ud3tn_parse_eid_string(&out, s);

	TEST_ASSERT_EQUAL(UD3TN_SUCCESS, rv);
	TEST_ASSERT_EQUAL_STRING(s, out.uri);
	assert_zero_tail(out.uri, strlen(s), sizeof(out.uri));

	// NULL params
	TEST_ASSERT_EQUAL(UD3TN_EINVAL, ud3tn_parse_eid_string(NULL, "x"));
	TEST_ASSERT_EQUAL(UD3TN_EINVAL, ud3tn_parse_eid_string(&out, NULL));

	// Too long input
	char *const too_long = mk_filled(sizeof(out.uri), 'A');

	TEST_ASSERT_EQUAL(UD3TN_EINVAL, ud3tn_parse_eid_string(&out, too_long));
	free(too_long);

	// Empty string rejected (snprintf("") == 0 leads to EINVAL)
	memset(&out, 0xEE, sizeof(out));
	TEST_ASSERT_EQUAL(UD3TN_EINVAL, ud3tn_parse_eid_string(&out, ""));
}

TEST(aapv2_client, aap2_uapi_ud3tn_set_payload)
{
	// Success copy and length
	const uint8_t src[] = {1, 2, 3, 4, 5};
	const uint32_t n = (uint32_t)ARRAY_LENGTH(src);
	uint8_t *const dst_buf = (uint8_t *)malloc(n);

	TEST_ASSERT_NOT_NULL(dst_buf);
	memset(dst_buf, 0x00, n);

	ud3tn_bundle_payload_t p = {0};

	p.buf.buf_val = (char *)dst_buf;
	p.buf.buf_len = 0;
	p.status_report = NULL;

	const ud3tn_error_t rv = ud3tn_set_payload(&p, src, n);

	TEST_ASSERT_EQUAL(UD3TN_SUCCESS, rv);
	TEST_ASSERT_EQUAL_UINT32(n, p.buf.buf_len);
	TEST_ASSERT_EQUAL_UINT8_ARRAY(src, dst_buf, n);

	// NULL out_payload
	TEST_ASSERT_EQUAL(UD3TN_EINVAL, ud3tn_set_payload(NULL, src, n));
	// NULL buf
	TEST_ASSERT_EQUAL(UD3TN_EINVAL, ud3tn_set_payload(&p, NULL, n));
	// NULL out_payload->buf.buf_val
	p.buf.buf_val = NULL;
	TEST_ASSERT_EQUAL(UD3TN_EINVAL, ud3tn_set_payload(&p, src, n));

	free(dst_buf);
}

TEST_GROUP_RUNNER(aapv2_client)
{
	RUN_TEST_CASE(aapv2_client, aap2_client_get_eid_for_agent);
	RUN_TEST_CASE(aapv2_client, aap2_uapi_ud3tn_copy_eid);
	RUN_TEST_CASE(aapv2_client, aap2_uapi_ud3tn_parse_eid_string);
	RUN_TEST_CASE(aapv2_client, aap2_uapi_ud3tn_set_payload);
}
