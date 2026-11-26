/**
 * Looking Glass
 * Copyright © 2017-2026 The Looking Glass Authors
 * https://looking-glass.io
 *
 * This program is free software; you can redistribute it and/or modify it
 * under the terms of the GNU General Public License as published by the Free
 * Software Foundation; either version 2 of the License, or (at your option)
 * any later version.
 *
 * This program is distributed in the hope that it will be useful, but WITHOUT
 * ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or
 * FITNESS FOR A PARTICULAR PURPOSE. See the GNU General Public License for
 * more details.
 *
 * You should have received a copy of the GNU General Public License along
 * with this program; if not, write to the Free Software Foundation, Inc., 59
 * Temple Place, Suite 330, Boston, MA 02111-1307 USA
 */

#include "test.h"

#include <cpuid.h>
#include <immintrin.h>
#include <pthread.h>
#include <stdatomic.h>
#include <stdint.h>
#include <string.h>
#include <unistd.h>

#define XSAVE   (1U << 26)
#define OSXSAVE (1U << 27)
#define AVX     (1U << 28)
#define AVX2    (1U << 5)

static unsigned int leaf1 = XSAVE | OSXSAVE | AVX;
static unsigned int leaf7 = AVX2;
static uint64_t xcr0 = 0x6;
static atomic_uint cpuidCalls;
static atomic_uint xgetbvCalls;
static pthread_barrier_t barrier;

static void fakeCpuid(unsigned int leaf, unsigned int subleaf,
    unsigned int * a, unsigned int * b, unsigned int * c, unsigned int * d)
{
  CHECK(subleaf == 0);
  atomic_fetch_add_explicit(&cpuidCalls, 1, memory_order_relaxed);
  /* Widen the first-use window for the concurrent initialization case. */
  usleep(1000);
  *a = *b = *c = *d = 0;
  if (leaf == 1)
    *c = leaf1;
  else
  {
    CHECK(leaf == 7);
    *b = leaf7;
  }
}

static uint64_t fakeXgetbv(unsigned int index)
{
  CHECK(index == 0);
  atomic_fetch_add_explicit(&xgetbvCalls, 1, memory_order_relaxed);
  return xcr0;
}

/* Exercise the production detector and cache without depending on the host's
 * CPUID flags or executing XGETBV for simulated unsupported CPUs. */
#undef __cpuid_count
#define __cpuid_count(leaf, subleaf, a, b, c, d) \
  fakeCpuid((leaf), (subleaf), &(a), &(b), &(c), &(d))
#undef _xgetbv
#define _xgetbv(index) fakeXgetbv(index)
#include "../../common/src/cpuinfo.c"

static void verifyFeatures(const CPUInfoFeatures * features)
{
  const unsigned int required = XSAVE | OSXSAVE | AVX;
  const bool canQuery = (leaf1 & required) == required;
  const bool canUseAVX = canQuery && (xcr0 & 0x6) == 0x6;
  CHECK(features->avx == canUseAVX);
  CHECK(features->avx2 == (canUseAVX && (leaf7 & AVX2)));
  CHECK(atomic_load(&cpuidCalls) == 2);
  CHECK(atomic_load(&xgetbvCalls) == (canQuery ? 1U : 0U));
}

static void waitForStart(void)
{
  const int result = pthread_barrier_wait(&barrier);
  CHECK(result == 0 || result == PTHREAD_BARRIER_SERIAL_THREAD);
}

static void * readFeatures(void * opaque)
{
  const CPUInfoFeatures ** result = opaque;
  waitForStart();
  *result = cpuInfo_getFeatures();
  for (int i = 0; i < 32; ++i)
    CHECK(cpuInfo_getFeatures() == *result);
  return NULL;
}

static void testConcurrent(void)
{
  pthread_t threads[8];
  const CPUInfoFeatures * results[8] = {0};
  CHECK(pthread_barrier_init(&barrier, NULL, 9) == 0);
  for (unsigned int i = 0; i < 8; ++i)
    CHECK(pthread_create(&threads[i], NULL, readFeatures, &results[i]) == 0);
  waitForStart();
  for (unsigned int i = 0; i < 8; ++i)
  {
    CHECK(pthread_join(threads[i], NULL) == 0);
    CHECK(results[i] == results[0]);
  }
  CHECK(pthread_barrier_destroy(&barrier) == 0);
  verifyFeatures(results[0]);
}

int main(int argc, char ** argv)
{
  CHECK(argc == 2);
  if (!strcmp(argv[1], "concurrent"))
  {
    testConcurrent();
    return 0;
  }

  if (!strcmp(argv[1], "no-xsave"))
    leaf1 &= ~XSAVE;
  else if (!strcmp(argv[1], "no-osxsave"))
    leaf1 &= ~OSXSAVE;
  else if (!strcmp(argv[1], "no-avx"))
    leaf1 &= ~AVX;
  else if (!strcmp(argv[1], "xmm-only"))
    xcr0 = 0x2;
  else if (!strcmp(argv[1], "ymm-only"))
    xcr0 = 0x4;
  else if (!strcmp(argv[1], "no-state"))
    xcr0 = 0;
  else if (!strcmp(argv[1], "avx-only"))
    leaf7 = 0;
  else
    CHECK(!strcmp(argv[1], "cache"));

  const CPUInfoFeatures * features = cpuInfo_getFeatures();
  for (int i = 0; i < 32; ++i)
    CHECK(cpuInfo_getFeatures() == features);
  verifyFeatures(features);
  return 0;
}
