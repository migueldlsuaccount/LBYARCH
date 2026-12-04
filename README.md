# Dot Product Kernel: C vs. x86-64 Assembly (Scalar SIMD)

**Student:** Sybingco, Miguel  **Course / Section:** S30E **Date:** DECEMBER 4, 2026

Kernel:

```
sdot = sum_{i=1..n} a_i * b_i = a1*b1 + a2*b2 + ... + an*bn
```

A and B are double-precision vectors, `n` is an integer, and `sdot` is a double-precision scalar stored in memory.
The kernel is implemented twice (C and x86-64 assembly), run from one C main program, timed, and checked for correctness.

**Video demo (source code, compilation, execution of C and x86-64):** _[paste video link here]_

---

## 1. Project contents

| File | Purpose |
|---|---|
| `main.c` | C main program: allocates and initializes A and B, C kernel `dot_c`, timing, correctness check, printing |
| `dot_asm.asm` | x86-64 MASM kernel `dot_asm`, using **scalar SIMD (SSE2) registers and instructions** |
| `DotProduct.sln`, `DotProduct.vcxproj` | Visual Studio project (x64, Debug and Release) |
| `screenshots/` | Program output screenshots (Debug and Release) |

### How to build and run
1. Install Visual Studio with **Desktop development with C++** (includes MASM).
2. Open `DotProduct.sln` (accept *Retarget solution* if asked).
3. Select **x64** and **Debug** or **Release**.
4. **Build → Rebuild Solution**, then **Ctrl+F5** (Start Without Debugging).

---

## 2. Implementation

### C kernel (`main.c`)
```c
void dot_c(long long n, const double *A, const double *B, double *sdot)
{
    double sum = 0.0;
    for (long long i = 0; i < n; i++)
        sum += A[i] * B[i];
    *sdot = sum;
}
```

### x86-64 kernel (`dot_asm.asm`, Microsoft x64 calling convention)

| Register | Argument |
|---|---|
| `RCX` | `n` (vector length) |
| `RDX` | address of `A` |
| `R8`  | address of `B` |
| `R9`  | address of `sdot` (result is stored here) |

```asm
        xorpd   xmm0, xmm0              ; sum = 0.0
        test    rcx, rcx
        jle     store_result
dot_loop:
        movsd   xmm1, qword ptr [rdx]   ; xmm1 = A[i]
        mulsd   xmm1, qword ptr [r8]    ; xmm1 = A[i] * B[i]
        addsd   xmm0, xmm1              ; sum += A[i] * B[i]
        add     rdx, 8
        add     r8, 8
        dec     rcx
        jnz     dot_loop
store_result:
        movsd   qword ptr [r9], xmm0    ; *sdot = sum
        ret
```
**Scalar SIMD registers:** `XMM0`, `XMM1`.
**Scalar SIMD floating-point instructions:** `xorpd`, `movsd`, `mulsd`, `addsd`.

### Main program and method
- A and B are filled with reproducible pseudo-random doubles in [0, 1) (xorshift64, fixed seed). The same data is used by both kernels.
- Both kernels are called the same way: `kernel(n, A, B, &sdot)`.
- **Only the kernel call is timed**, using `QueryPerformanceCounter` immediately before and after it. Allocation, initialization, and printing are not timed.
- Each kernel is run **20 times** per vector size; the average (plus min and max) is reported.
- **Correctness:** the C result is the answer key. The x86-64 result passes if the relative difference is at most 1e-9. The program prints `x86-64 kernel output is CORRECT` or `WRONG`.
- Vector sizes: n = 2^20, 2^24, and **2^28**. 2^30 was reduced to 2^28 (A and B = 4 GiB total), as allowed by the assignment. _[state your RAM and why 2^30 was not used, e.g. "2^30 needs 16 GiB; this PC has __ GB RAM"]_

### Test machine
- CPU: _[fill in, from Task Manager → Performance → CPU]_
- RAM: _[fill in]_
- OS: _[e.g. Windows 10/11]_  Visual Studio version: _[fill in]_
- Compiler settings: Debug = `/Od`; Release = `/O2` (MSVC defaults), platform x64.

---

## 3. Program output and correctness check

Both kernels print their result in the same run, and the correctness check is printed under each pair.

### C version output (Debug and Release)
**Debug**

![C output - Debug](screenshots/debug_output.png)

**Release**

![C output - Release](screenshots/release_output.png)

### x86-64 version output with correctness check (Debug and Release)
**Debug**

![x86-64 output - Debug](screenshots/debug_output.png)

**Release**

![x86-64 output - Release](screenshots/release_output.png)

Result values (identical for C and x86-64, difference `|diff| = 0`, in every case reported `CORRECT`):

| n | sdot (C) | sdot (x86-64) | Check |
|---|---|---|---|
| 2^20 | 262291.2448536992 | 262291.2448536992 | CORRECT |
| 2^24 | 4194731.9860939393 | 4194731.9860939393 | CORRECT |
| 2^28 | 67104872.5100721121 | 67104872.5100721121 | CORRECT |

Both kernels add the products in the same order (i = 0, 1, 2, ...), so the floating-point sums match exactly.

---

## 4. Comparative execution time (kernel only, average of 20 runs)

### Debug mode (x64)

| n | C avg (ms) | x86-64 avg (ms) | C / x86-64 | C min - max (ms) | x86-64 min - max (ms) | C GB/s | x86-64 GB/s |
|---|---|---|---|---|---|---|---|
| 2^20 | 2.4227 | 0.6243 | 3.880 | 2.3786 - 2.5363 | 0.6025 - 0.6841 | 6.92 | 26.87 |
| 2^24 | 38.9765 | 10.5945 | 3.679 | 38.5826 - 39.6533 | 10.2432 - 11.1024 | 6.89 | 25.34 |
| 2^28 | 637.2484 | 187.8725 | 3.392 | 624.2812 - 665.1467 | 175.6071 - 215.3591 | 6.74 | 22.86 |

### Release mode (x64)

| n | C avg (ms) | x86-64 avg (ms) | C / x86-64 | C min - max (ms) | x86-64 min - max (ms) | C GB/s | x86-64 GB/s |
|---|---|---|---|---|---|---|---|
| 2^20 | 0.6745 | 0.6595 | 1.023 | 0.6282 - 0.7884 | 0.6251 - 0.7336 | 24.88 | 25.44 |
| 2^24 | 11.1343 | 11.1487 | 0.999 | 10.5202 - 12.3955 | 10.5682 - 11.9667 | 24.11 | 24.08 |
| 2^28 | 202.2368 | 177.4414 | 1.140 | 174.2690 - 242.2374 | 164.0389 - 192.8679 | 21.24 | 24.20 |

(GB/s = 16 bytes per element, i.e. reading A and B, divided by the average time. A ratio above 1 means the x86-64 kernel was faster.)

### Time per element (ns) = average time / n

| Mode | Kernel | 2^20 | 2^24 | 2^28 |
|---|---|---|---|---|
| Debug | C | 2.31 | 2.32 | 2.37 |
| Debug | x86-64 | 0.60 | 0.63 | 0.70 |
| Release | C | 0.64 | 0.66 | 0.75 |
| Release | x86-64 | 0.63 | 0.66 | 0.66 |

---

## 5. Analysis

**Debug mode.** The x86-64 kernel was about 3.4x to 3.9x faster than the C kernel at every size (C ≈ 2.3 ns per element vs. ≈ 0.6-0.7 ns). Debug (`/Od`) compiles the C loop without optimization: the loop counter, the pointers, and the running sum are kept in stack memory and reloaded and stored on every iteration, and the sum's dependency passes through memory. The hand-written assembly keeps the sum in `XMM0` and the pointers and counter in registers, so it has none of that overhead.

**Release mode.** With `/O2` the C compiler produces essentially the same scalar loop as the assembly, so the two are nearly tied: 1.02x at 2^20 and 1.00x at 2^24. At 2^28 the assembly looks 1.14x faster by average, but the C run's max (242 ms) is far above its min (174 ms), which points to background noise; comparing the fastest runs gives a ratio of only 1.06 (174.3 ms vs. 164.0 ms). C Release is about 3.2x to 3.6x faster than C Debug, while the assembly changes by only about +-6% between Debug and Release because it is the same machine code in both builds; that spread is run-to-run noise.

**Scaling and bottleneck.** Time grows about 16x for each 16x increase in n (2^20 → 2^24 → 2^28) for every version, so the kernels scale linearly, as expected for an O(n) loop. The time per element stays almost flat at roughly 0.6-0.7 ns for the fast versions, even though the data grows from 16 MiB to 4 GiB, and throughput stays near 24 GB/s. A flat profile like this is typical of a loop limited by the dependency between consecutive `addsd` instructions: each addition must wait for the previous sum, so the CPU cannot overlap iterations. Memory bandwidth at about 24 GB/s is also close to what a single thread can usually reach, so the two limits are probably close here. A version with several independent accumulators (loop unrolling) would be the way to separate them, and it could be faster. It would also change the order of the additions, so the result could differ in the last digits and the correctness check would need a tolerance.

**Correctness.** The x86-64 result matched the C answer key exactly (`|diff| = 0`) for all three sizes in both build modes, since both kernels sum in the same order.

**Conclusion.** The scalar SIMD assembly kernel is correct. It is much faster than unoptimized (Debug) C and about equal to optimized (Release) C, because both are limited by the same sequential floating-point additions.

---

## 6. Requirement checklist

- [x] Kernel written in C and in x86-64 assembly
- [x] Uses scalar SIMD registers (`XMM0`, `XMM1`) and scalar SIMD floating-point instructions (`movsd`, `mulsd`, `addsd`)
- [x] `n` integer; A, B, `sdot` double precision; result stored in memory location `sdot`
- [x] C main program initializes the data and calls both kernels
- [x] Result displayed for both versions
- [x] Kernel-only timing in Debug and Release
- [x] n = 2^20, 2^24, and 2^28 (2^30 reduced as allowed)
- [x] 20 runs per version, average reported
- [x] Correctness checked against the C answer key
- [x] Screenshots, comparative table, analysis (this README)
- [x] Video (link at the top)
- [x] Visual Studio project folder with all source files
