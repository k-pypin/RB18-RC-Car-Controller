// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#define LOOP_SAMPLES 16128u
#ifdef RASTAR_CAPTURE_TIMING
#define LEAD_US 197u
#define TRAIL_US 27u
#define OVERLAP_US 392u
#define SWITCH_US 397u
#define STOP_US 789u
#else
#define LEAD_US 8u
#define TRAIL_US 4u
#define OVERLAP_US 240u
#define SWITCH_US 312u
#define STOP_US 580u
#endif
