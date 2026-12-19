#include "athena.h"

#include <stdio.h>
#include <string.h>

#define ATHENA_TEST_CHECK(expression)                                   \
	if (!(expression))                                                  \
	{                                                                   \
		printf("streaming policy check failed at line %d\n", __LINE__); \
		return 1;                                                       \
	}                                                                   \
	else                                                                \
		((void)0)

static athena_streaming_config_t make_config(void)
{
	athena_streaming_config_t config = athena_streaming_config_create();
	config.budget_bytes = 1000u;
	config.reserve_bytes = 100u;
	config.initial_capacity_bytes = 100u;
	config.large_request_bytes = 400u;
	config.stream_chunk_bytes = 128u;
	config.warmup_frames = 4u;
	config.window_size = 4u;
	config.sustain_samples = 2u;
	config.high_threshold = 80u;
	config.low_threshold = 40u;
	config.headroom_percent = 25u;
	config.runtime_flags = ATHENA_STREAM_RUNTIME_CPU;
	return config;
}

static athena_status_t snapshot(
	const athena_streaming_policy_t* policy, athena_streaming_stats_t* stats)
{
	const athena_status_t status =
		athena_streaming_policy_snapshot(policy, stats);
	ATHENA_TEST_CHECK(status == ATHENA_STATUS_SUCCESS);
	return status;
}

int main(void)
{
	athena_streaming_config_t config = make_config();
	athena_streaming_policy_t policy;
	athena_stream_decision_t decision;
	athena_streaming_stats_t stats;
	athena_feature_set_t compiled = athena_get_compiled_features();
	athena_config_t feature_config = athena_config_create();
	ATHENA_TEST_CHECK(athena_feature_set_contains(
						  &compiled, ATHENA_FEATURE_CPU_STREAMING) != 0u);
	ATHENA_TEST_CHECK(athena_feature_set_contains(
						  &compiled, ATHENA_FEATURE_GPU_STREAMING) != 0u);
	ATHENA_TEST_CHECK(athena_feature_set_contains(
						  &compiled, ATHENA_FEATURE_STREAMING_POLICY) != 0u);
	ATHENA_TEST_CHECK(
		athena_config_set_feature(&feature_config, ATHENA_FEATURE_CPU_STREAMING,
			1u) == ATHENA_STATUS_SUCCESS);
	ATHENA_TEST_CHECK(
		athena_config_validate(&feature_config) == ATHENA_STATUS_SUCCESS);
	ATHENA_TEST_CHECK(athena_streaming_policy_init(&policy, &config,
						  ATHENA_STREAM_DOMAIN_CPU) == ATHENA_STATUS_SUCCESS);
	ATHENA_TEST_CHECK(
		athena_streaming_policy_set_runtime(&policy,
			ATHENA_STREAM_RUNTIME_GPU) == ATHENA_STATUS_INVALID_ARGUMENT);
	ATHENA_TEST_CHECK(athena_streaming_policy_frame(&policy, 50u, 0u) ==
		ATHENA_STATUS_SUCCESS);
	ATHENA_TEST_CHECK(athena_streaming_policy_admit(&policy, 50u, 0u,
						  &decision) == ATHENA_STATUS_SUCCESS);
	ATHENA_TEST_CHECK(decision.action == ATHENA_STREAM_ACTION_RESIDENT);
	ATHENA_TEST_CHECK(decision.target_capacity_bytes == 100u);
	ATHENA_TEST_CHECK(athena_streaming_policy_admit(&policy, 200u, 0u,
						  &decision) == ATHENA_STATUS_SUCCESS);
	ATHENA_TEST_CHECK(decision.action == ATHENA_STREAM_ACTION_STREAM);
	ATHENA_TEST_CHECK(decision.chunk_bytes == 128u);
	ATHENA_TEST_CHECK(
		athena_streaming_policy_admit(&policy, 1500u,
			ATHENA_STREAM_HINT_SEQUENTIAL, &decision) == ATHENA_STATUS_SUCCESS);
	ATHENA_TEST_CHECK(decision.action == ATHENA_STREAM_ACTION_STREAM);
	ATHENA_TEST_CHECK((decision.flags & ATHENA_STREAM_DECISION_BYPASS) != 0u);
	ATHENA_TEST_CHECK(athena_streaming_policy_set_runtime(&policy, 0u) ==
		ATHENA_STATUS_SUCCESS);
	ATHENA_TEST_CHECK(athena_streaming_policy_admit(&policy, 1500u,
						  ATHENA_STREAM_HINT_SEQUENTIAL,
						  &decision) == ATHENA_STATUS_OUT_OF_MEMORY);
	ATHENA_TEST_CHECK(decision.action == ATHENA_STREAM_ACTION_REJECT);
	ATHENA_TEST_CHECK(athena_streaming_policy_set_runtime(&policy,
						  ATHENA_STREAM_RUNTIME_CPU) == ATHENA_STATUS_SUCCESS);

	config.warmup_frames = 2u;
	ATHENA_TEST_CHECK(athena_streaming_policy_init(&policy, &config,
						  ATHENA_STREAM_DOMAIN_CPU) == ATHENA_STATUS_SUCCESS);
	ATHENA_TEST_CHECK(athena_streaming_policy_frame(&policy, 50u, 0u) ==
		ATHENA_STATUS_SUCCESS);
	ATHENA_TEST_CHECK(athena_streaming_policy_frame(&policy, 900u, 0u) ==
		ATHENA_STATUS_SUCCESS);
	ATHENA_TEST_CHECK(athena_streaming_policy_frame(&policy, 50u, 0u) ==
		ATHENA_STATUS_SUCCESS);
	ATHENA_TEST_CHECK(snapshot(&policy, &stats) == ATHENA_STATUS_SUCCESS);
	ATHENA_TEST_CHECK(stats.high_water_bytes == 900u);
	ATHENA_TEST_CHECK(stats.high_pressure == 0u);
	ATHENA_TEST_CHECK(athena_streaming_policy_admit(&policy, 100u, 0u,
						  &decision) == ATHENA_STATUS_SUCCESS);
	ATHENA_TEST_CHECK(decision.action == ATHENA_STREAM_ACTION_STREAM);
	ATHENA_TEST_CHECK(snapshot(&policy, &stats) == ATHENA_STATUS_SUCCESS);
	ATHENA_TEST_CHECK(stats.growth_count == 0u);

	ATHENA_TEST_CHECK(athena_streaming_policy_init(&policy, &config,
						  ATHENA_STREAM_DOMAIN_CPU) == ATHENA_STATUS_SUCCESS);
	ATHENA_TEST_CHECK(athena_streaming_policy_frame(&policy, 850u, 0u) ==
		ATHENA_STATUS_SUCCESS);
	ATHENA_TEST_CHECK(athena_streaming_policy_frame(&policy, 50u, 0u) ==
		ATHENA_STATUS_SUCCESS);
	ATHENA_TEST_CHECK(athena_streaming_policy_frame(&policy, 850u, 0u) ==
		ATHENA_STATUS_SUCCESS);
	ATHENA_TEST_CHECK(athena_streaming_policy_frame(&policy, 50u, 0u) ==
		ATHENA_STATUS_SUCCESS);
	ATHENA_TEST_CHECK(snapshot(&policy, &stats) == ATHENA_STATUS_SUCCESS);
	ATHENA_TEST_CHECK(stats.high_pressure == 0u);
	ATHENA_TEST_CHECK(athena_streaming_policy_admit(&policy, 200u, 0u,
						  &decision) == ATHENA_STATUS_SUCCESS);
	ATHENA_TEST_CHECK(decision.action == ATHENA_STREAM_ACTION_STREAM);
	ATHENA_TEST_CHECK(athena_streaming_policy_frame(&policy, 850u, 0u) ==
		ATHENA_STATUS_SUCCESS);
	ATHENA_TEST_CHECK(athena_streaming_policy_frame(&policy, 850u, 0u) ==
		ATHENA_STATUS_SUCCESS);
	ATHENA_TEST_CHECK(athena_streaming_policy_admit(&policy, 50u, 0u,
						  &decision) == ATHENA_STATUS_SUCCESS);
	ATHENA_TEST_CHECK(decision.action == ATHENA_STREAM_ACTION_GROW);
	ATHENA_TEST_CHECK(decision.target_capacity_bytes == 900u);
	ATHENA_TEST_CHECK(athena_streaming_policy_frame(&policy, 50u, 0u) ==
		ATHENA_STATUS_SUCCESS);
	ATHENA_TEST_CHECK(athena_streaming_policy_frame(&policy, 50u, 0u) ==
		ATHENA_STATUS_SUCCESS);
	ATHENA_TEST_CHECK(snapshot(&policy, &stats) == ATHENA_STATUS_SUCCESS);
	ATHENA_TEST_CHECK(stats.high_pressure == 0u);
	for (uint16_t iteration = 0u; iteration < 16u; ++iteration)
	{
		ATHENA_TEST_CHECK(athena_streaming_policy_frame(&policy, 400u, 0u) ==
			ATHENA_STATUS_SUCCESS);
		ATHENA_TEST_CHECK(athena_streaming_policy_admit(&policy, 100u, 0u,
							  &decision) == ATHENA_STATUS_SUCCESS);
		ATHENA_TEST_CHECK(decision.action == ATHENA_STREAM_ACTION_RESIDENT);
		ATHENA_TEST_CHECK(decision.target_capacity_bytes == 900u);
	}
	ATHENA_TEST_CHECK(snapshot(&policy, &stats) == ATHENA_STATUS_SUCCESS);
	ATHENA_TEST_CHECK(stats.growth_count == 1u);
	ATHENA_TEST_CHECK(stats.ema_bytes != 0u);
	ATHENA_TEST_CHECK(stats.window_peak_bytes <= 900u);

	config = make_config();
	ATHENA_TEST_CHECK(athena_streaming_policy_init(&policy, &config,
						  ATHENA_STREAM_DOMAIN_CPU) == ATHENA_STATUS_SUCCESS);
	ATHENA_TEST_CHECK(athena_streaming_policy_frame(&policy, 50u, 0u) ==
		ATHENA_STATUS_SUCCESS);
	ATHENA_TEST_CHECK(athena_streaming_policy_frame(&policy, 810u, 0u) ==
		ATHENA_STATUS_SUCCESS);
	ATHENA_TEST_CHECK(athena_streaming_policy_frame(&policy, 810u, 0u) ==
		ATHENA_STATUS_SUCCESS);
	ATHENA_TEST_CHECK(athena_streaming_policy_admit(&policy, 50u, 0u,
						  &decision) == ATHENA_STATUS_SUCCESS);
	ATHENA_TEST_CHECK(decision.action == ATHENA_STREAM_ACTION_STREAM);
	ATHENA_TEST_CHECK(athena_streaming_policy_frame(&policy, 810u, 0u) ==
		ATHENA_STATUS_SUCCESS);
	ATHENA_TEST_CHECK(athena_streaming_policy_admit(&policy, 50u, 0u,
						  &decision) == ATHENA_STATUS_SUCCESS);
	ATHENA_TEST_CHECK(decision.action == ATHENA_STREAM_ACTION_GROW);
	ATHENA_TEST_CHECK(decision.target_capacity_bytes == 900u);
	ATHENA_TEST_CHECK(athena_streaming_policy_frame(&policy, 850u, 50u) ==
		ATHENA_STATUS_SUCCESS);
	for (uint16_t iteration = 0u; iteration < 32u; ++iteration)
	{
		ATHENA_TEST_CHECK(athena_streaming_policy_admit(&policy, 50u, 0u,
							  &decision) == ATHENA_STATUS_SUCCESS);
		ATHENA_TEST_CHECK(decision.action == ATHENA_STREAM_ACTION_RESIDENT);
	}
	ATHENA_TEST_CHECK(snapshot(&policy, &stats) == ATHENA_STATUS_SUCCESS);
	ATHENA_TEST_CHECK(stats.growth_count == 1u);
	ATHENA_TEST_CHECK(stats.high_water_bytes == 900u);
	ATHENA_TEST_CHECK(stats.target_capacity_bytes == 900u);

	config.mode = ATHENA_STREAM_MODE_GROWTH;
	config.runtime_flags = 0u;
	ATHENA_TEST_CHECK(athena_streaming_policy_init(&policy, &config,
						  ATHENA_STREAM_DOMAIN_CPU) == ATHENA_STATUS_SUCCESS);
	ATHENA_TEST_CHECK(athena_streaming_policy_admit(&policy, 50u, 0u,
						  &decision) == ATHENA_STATUS_SUCCESS);
	ATHENA_TEST_CHECK(decision.action == ATHENA_STREAM_ACTION_RESIDENT);
	ATHENA_TEST_CHECK(athena_streaming_policy_admit(&policy, 200u, 0u,
						  &decision) == ATHENA_STATUS_SUCCESS);
	ATHENA_TEST_CHECK(decision.action == ATHENA_STREAM_ACTION_GROW);
	ATHENA_TEST_CHECK(decision.target_capacity_bytes == 200u);
	ATHENA_TEST_CHECK(athena_streaming_policy_frame(&policy, 50u, 0u) ==
		ATHENA_STATUS_SUCCESS);
	ATHENA_TEST_CHECK(athena_streaming_policy_admit(&policy, 150u, 0u,
						  &decision) == ATHENA_STATUS_SUCCESS);
	ATHENA_TEST_CHECK(decision.action == ATHENA_STREAM_ACTION_RESIDENT);
	ATHENA_TEST_CHECK(athena_streaming_policy_frame(&policy, 850u, 0u) ==
		ATHENA_STATUS_SUCCESS);
	ATHENA_TEST_CHECK(athena_streaming_policy_admit(&policy, 10u, 0u,
						  &decision) == ATHENA_STATUS_SUCCESS);
	ATHENA_TEST_CHECK(decision.action == ATHENA_STREAM_ACTION_GROW);
	ATHENA_TEST_CHECK(decision.target_capacity_bytes == 860u);
	ATHENA_TEST_CHECK(athena_streaming_policy_frame(&policy, 860u, 0u) ==
		ATHENA_STATUS_SUCCESS);
	ATHENA_TEST_CHECK(athena_streaming_policy_admit(&policy, 41u, 0u,
						  &decision) == ATHENA_STATUS_OUT_OF_MEMORY);
	ATHENA_TEST_CHECK(snapshot(&policy, &stats) == ATHENA_STATUS_SUCCESS);
	ATHENA_TEST_CHECK(stats.growth_count == 2u);

	config = make_config();
	config.mode = ATHENA_STREAM_MODE_FIXED;
	ATHENA_TEST_CHECK(athena_streaming_policy_init(&policy, &config,
						  ATHENA_STREAM_DOMAIN_CPU) == ATHENA_STATUS_SUCCESS);
	ATHENA_TEST_CHECK(athena_streaming_policy_frame(&policy, 50u, 0u) ==
		ATHENA_STATUS_SUCCESS);
	ATHENA_TEST_CHECK(athena_streaming_policy_admit(&policy, 50u, 0u,
						  &decision) == ATHENA_STATUS_SUCCESS);
	ATHENA_TEST_CHECK(decision.action == ATHENA_STREAM_ACTION_RESIDENT);
	ATHENA_TEST_CHECK(athena_streaming_policy_admit(&policy, 200u, 0u,
						  &decision) == ATHENA_STATUS_SUCCESS);
	ATHENA_TEST_CHECK(decision.action == ATHENA_STREAM_ACTION_STREAM);
	ATHENA_TEST_CHECK(snapshot(&policy, &stats) == ATHENA_STATUS_SUCCESS);
	ATHENA_TEST_CHECK(stats.growth_count == 0u);

	config.reserve_bytes = 200u;
	ATHENA_TEST_CHECK(athena_streaming_policy_init(&policy, &config,
						  ATHENA_STREAM_DOMAIN_CPU) == ATHENA_STATUS_SUCCESS);
	ATHENA_TEST_CHECK(athena_streaming_policy_frame(&policy, 750u, 150u) ==
		ATHENA_STATUS_SUCCESS);
	ATHENA_TEST_CHECK(athena_streaming_policy_admit(&policy, 100u, 0u,
						  &decision) == ATHENA_STATUS_SUCCESS);
	ATHENA_TEST_CHECK(decision.action == ATHENA_STREAM_ACTION_STREAM);
	ATHENA_TEST_CHECK(
		athena_streaming_policy_admit(&policy, 50u, ATHENA_STREAM_HINT_PINNED,
			&decision) == ATHENA_STATUS_SUCCESS);
	ATHENA_TEST_CHECK(decision.action == ATHENA_STREAM_ACTION_RESIDENT);
	ATHENA_TEST_CHECK(
		(decision.flags & ATHENA_STREAM_DECISION_USES_RESERVE) != 0u);
	ATHENA_TEST_CHECK(athena_streaming_policy_frame(&policy, 750u, 200u) ==
		ATHENA_STATUS_SUCCESS);
	ATHENA_TEST_CHECK(
		athena_streaming_policy_admit(&policy, 1u, ATHENA_STREAM_HINT_PINNED,
			&decision) == ATHENA_STATUS_OUT_OF_MEMORY);
	ATHENA_TEST_CHECK(athena_streaming_policy_admit(&policy, 50u,
						  ATHENA_STREAM_HINT_IN_FLIGHT,
						  &decision) == ATHENA_STATUS_OUT_OF_MEMORY);
	ATHENA_TEST_CHECK(athena_streaming_policy_frame(&policy, 750u, 150u) ==
		ATHENA_STATUS_SUCCESS);
	ATHENA_TEST_CHECK(athena_streaming_policy_set_runtime(&policy, 0u) ==
		ATHENA_STATUS_SUCCESS);
	ATHENA_TEST_CHECK(
		athena_streaming_policy_admit(&policy, 50u, ATHENA_STREAM_HINT_PINNED,
			&decision) == ATHENA_STATUS_SUCCESS);
	ATHENA_TEST_CHECK(decision.action == ATHENA_STREAM_ACTION_RESIDENT);

	config = make_config();
	config.runtime_flags = 0u;
	ATHENA_TEST_CHECK(athena_streaming_policy_init(&policy, &config,
						  ATHENA_STREAM_DOMAIN_GPU) == ATHENA_STATUS_SUCCESS);
	ATHENA_TEST_CHECK(
		athena_streaming_policy_set_runtime(&policy,
			ATHENA_STREAM_RUNTIME_CPU) == ATHENA_STATUS_INVALID_ARGUMENT);
	ATHENA_TEST_CHECK(athena_streaming_policy_set_runtime(&policy,
						  ATHENA_STREAM_RUNTIME_GPU) == ATHENA_STATUS_SUCCESS);
	ATHENA_TEST_CHECK(
		athena_streaming_policy_admit(&policy, 2000u,
			ATHENA_STREAM_HINT_SEQUENTIAL, &decision) == ATHENA_STATUS_SUCCESS);
	ATHENA_TEST_CHECK(decision.action == ATHENA_STREAM_ACTION_STREAM);
	ATHENA_TEST_CHECK(decision.chunk_bytes == 128u);
	ATHENA_TEST_CHECK(snapshot(&policy, &stats) == ATHENA_STATUS_SUCCESS);
	ATHENA_TEST_CHECK(stats.runtime_flags == ATHENA_STREAM_RUNTIME_GPU);
	ATHENA_TEST_CHECK(athena_streaming_policy_set_runtime(&policy, 0u) ==
		ATHENA_STATUS_SUCCESS);
	ATHENA_TEST_CHECK(athena_streaming_policy_admit(&policy, 2000u,
						  ATHENA_STREAM_HINT_SEQUENTIAL,
						  &decision) == ATHENA_STATUS_OUT_OF_MEMORY);

	config.low_threshold = config.high_threshold;
	ATHENA_TEST_CHECK(
		athena_streaming_policy_init(&policy, &config,
			ATHENA_STREAM_DOMAIN_CPU) == ATHENA_STATUS_INVALID_ARGUMENT);
	memset(&policy, 0, sizeof(policy));
	ATHENA_TEST_CHECK(athena_streaming_policy_frame(&policy, 0u, 0u) ==
		ATHENA_STATUS_INVALID_STATE);
	ATHENA_TEST_CHECK(
		athena_streaming_policy_init(&policy, 0, ATHENA_STREAM_DOMAIN_CPU) ==
		ATHENA_STATUS_INVALID_ARGUMENT);

	printf("athena streaming policy smoke: success\n");
	return 0;
}
