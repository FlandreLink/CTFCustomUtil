#pragma once

#include <bit>
#include <cmath>
#include <cstdint>

namespace TFUtil::BitMath
{
	// 浮点指数部分如果为全为0，则为非规格数。
	// 非规格数：当一个数超过了浮点的存储范围，但同时也是非常接近0的数字，则会产生浮点下溢的情况；
	//		-例如float中，如果一个数为2^-135，此时浮点仍可存储该值，但会变为非常规数状态，会首先
	//			将隐式前导1移至尾数最高位，此时尾数已经右移丢失一位精度，随后尾位将再逻辑右移8位数进行表示
	//			，导致精度进一步丢失；
	// 浮点指数部分如果为全为1，则为特殊数：
	//		-当尾数全为0时，该浮点表示数值超出表达范围，即为无穷大；
	//		-当尾数全为1时，该浮点表示数值是错误的，记为NaN，例如尝试给负数开根号时，IEEE754标准就不知道如何运算，就会返回一个浮点NaN。

	template<typename T>
	concept bHasCustomCastFunction = requires(const T& InValue)
	{
		T::CastToBit(InValue);
	};

	// 尝试将4位或8位的平凡类型转换为bit类型.
	// -其他类型将要求实现CastToBit(const Type&)静态函数，返回值将由该函数决定.
	template<typename CastType>
	_NODISCARD constexpr auto CastToBit(const CastType& InValue)
	{
		using ClearType = std::remove_cvref_t<CastType>;

		if constexpr (std::is_trivially_copyable_v<ClearType> && sizeof(ClearType) == 4)
		{
			return std::bit_cast<uint32_t>(InValue);
		}
		else if constexpr (std::is_trivially_copyable_v<ClearType> && sizeof(ClearType) == 8)
		{
			return std::bit_cast<uint64_t>(InValue);
		}
		else
		{
			static_assert(bHasCustomCastFunction<ClearType>, 
				"类型未满足默认需求，且未拥有静态函数CastToBit(const Type&)");
		
			return ClearType::CastToBit(InValue);
		}
	}

	_NODISCARD  constexpr float BitToFloat(const uint32_t InValue)
	{
		return std::bit_cast<float>(InValue);
	}
	_NODISCARD  constexpr double BitToDouble(const uint64_t InValue)
	{
		return std::bit_cast<double>(InValue);
	}

	// 提取float的符号;1或-1
	_NODISCARD constexpr int ExtractFloatSign(const float InFloat)
	{
		const uint32_t FloatBit = CastToBit(InFloat);

		const int SignBit = static_cast<int>(FloatBit >> 31);

		return 1 - (SignBit << 1);
	}
	// 提取double的符号;1或-1
	_NODISCARD constexpr int ExtractDoubleSign(const double InDouble)
	{
		const uint64_t DoubleBit = CastToBit(InDouble);

		const int SignBit = static_cast<int>(DoubleBit >> 63);

		return 1 - (SignBit << 1);
	}

	// 提取float的指数部分
	_NODISCARD constexpr int ExtractFloatExponent(const float InFloat)
	{
		const std::uint32_t FloatBit = CastToBit(InFloat);

		// float指数存于23-30位，先移位去除实数部分
		// [& 0xFF] 相当于2的8次方-1的结果，用int二进制来表示可以将提取到的其它部分，包括符号位抹除；
		// float指数范围-126到127，是按uint8存储，所以最终结果需要-127提取
		return static_cast<int>((FloatBit >> 23) & 0xFF) - 127;
	}
	
	// 提取double的指数部分
	_NODISCARD constexpr int ExtractDoubleExponent(const double InDouble)
	{
		const std::uint64_t DoubleBit = CastToBit(InDouble);

		// double指数存于52-63位，先移位去除实数部分
		// [& 0x7FFULL] 相当于2的11次方-1的结果，用int二进制来表示可以将提取到的其它部分，包括符号位抹除；
		// double指数范围-1022 到 1023
		return static_cast<int>((DoubleBit >> 52) & 0x7FFULL) - 1023;
	}
	// 获取float的尾数位宽
	_NODISCARD  constexpr int GetFractionBitWidth(const float InFloat)
	{
		const int Exponent = ExtractFloatExponent(InFloat);

		if (Exponent >= 23)
			return 0;
		if (Exponent < 0)
			return 23;

		return (23 - Exponent);
	}
	// 获取double的尾数位宽
	_NODISCARD  constexpr int GetFractionBitWidth(const double InDouble)
	{
		const int Exponent = ExtractFloatExponent(InDouble);

		if (Exponent >= 52)
			return 0;
		if (Exponent < 0)
			return 52;

		return (52 - Exponent);
	}

	// 提取float无符号的尾数
	_NODISCARD constexpr uint32_t ExtractFloatMantissa(const float InFloat)
	{
		const uint32_t FloatBit = CastToBit(InFloat);

		return FloatBit & 0x7FFFFFu;
	}

	// 提取double无符号的尾数
	_NODISCARD constexpr uint64_t ExtractDoubleMantissa(const double InDouble)
	{
		const uint64_t DoubleBit = CastToBit(InDouble);

		return DoubleBit & 0xFFFFFFFFFFFFFu;
	}

	// 快速制作指定位数的全1的BitMask
	constexpr uint64_t MakeLowMask_U64(const int Bits) noexcept
	{
		if (Bits <= 0)
			return 0ULL;
		if (Bits >= 64)
			return ~0ULL;

		return (1ULL << Bits) - 1ULL;
	}
	constexpr uint32_t MakeLowMask_U32(const int Bits) noexcept
	{
		if (Bits <= 0)
			return 0ULL;
		if (Bits >= 32)
			return ~0ULL;

		return (1ULL << Bits) - 1ULL;
	}

	// 提取float的无符号小数位
	_NODISCARD constexpr uint32_t ExtractFloatFractionBits(const float InFloat)
	{
		const int Exponent = ExtractFloatExponent(InFloat);
		const int Width = GetFractionBitWidth(InFloat);

		if (Width == 0 || Exponent < 0)
			return 0u;

		return ExtractFloatMantissa(InFloat) & MakeLowMask_U32(Width);
	}
	// 提取double的无符号小数位
	_NODISCARD constexpr uint64_t ExtractDoubleFractionBits(const double InDouble)
	{
		const int Exponent = ExtractDoubleExponent(InDouble);
		const int Width = GetFractionBitWidth(InDouble);

		if (Width == 0 || Exponent < 0)
			return 0ULL;

		return ExtractDoubleMantissa(InDouble) & MakeLowMask_U64(Width);
	}

	constexpr uint64_t Pow10U64(int k) noexcept
	{
		uint64_t res = 1ULL;
		for (int i = 0; i < k; ++i)
			res *= 10ULL;

		return res;
	}

	// (A * B) >> Shift
	[[nodiscard]] constexpr uint64_t MulShiftRight_U64(
		const uint64_t A,
		const uint64_t B,
		const int Shift,
		const bool RoundToNearest) noexcept
	{
		if (A == 0ULL || B == 0ULL)
			return 0ULL;
		if (Shift >= 128)
			return 0ULL;

		const uint64_t a0 = A & 0xFFFFFFFFULL;
		const uint64_t a1 = A >> 32;
		const uint64_t b0 = B & 0xFFFFFFFFULL;
		const uint64_t b1 = B >> 32;

		// 128 位结果拆成 4 个 32 位段：w0 (bits 0..31), w1 (32..63), w2 (64..95), w3 (96..127)
		const uint64_t p00 = a0 * b0;
		const uint64_t p01 = a0 * b1;
		const uint64_t p10 = a1 * b0;
		const uint64_t p11 = a1 * b1;

		uint64_t w0 = p00 & 0xFFFFFFFFULL;
		uint64_t c = p00 >> 32;

		uint64_t w1 = (p01 & 0xFFFFFFFFULL) + (p10 & 0xFFFFFFFFULL) + c;
		c = w1 >> 32;
		w1 &= 0xFFFFFFFFULL;

		uint64_t w2 = (p01 >> 32) + (p10 >> 32) + (p11 & 0xFFFFFFFFULL) + c;
		c = w2 >> 32;
		w2 &= 0xFFFFFFFFULL;

		uint64_t w3 = (p11 >> 32) + c;

		const uint64_t lo64 = (w1 << 32) | w0;
		const uint64_t hi64 = (w3 << 32) | (w2 & 0xFFFFFFFFULL);

		if (Shift == 0)
			return lo64;

		uint64_t shifted = 0ULL;
		uint64_t rem_bit = 0ULL;

		if (Shift < 64)
		{
			shifted = (lo64 >> Shift) | (hi64 << (64 - Shift));
			rem_bit = (lo64 >> (Shift - 1)) & 0x1ULL;
		}
		else // 64 <= Shift < 128
		{
			const int s = Shift - 64;
			shifted = hi64 >> s;
			if (s == 0)
				rem_bit = (lo64 >> 63) & 0x1ULL;
			else
				rem_bit = (lo64 >> (s - 1)) & 0x1ULL;
		}

		if (RoundToNearest && rem_bit == 1ULL)
			shifted += 1ULL;

		return shifted;
	}

	// 5. 上层组合接口：提取小数部分并转为十进制整数（未指定 MaxDigits 时默认取 15 位，兼顾 double 精度与 uint64_t 安全范围）
	[[nodiscard]] constexpr uint64_t ExtractDecimalDigits_U64(
		const double InValue,
		const int MaxDigits = 15,
		const bool RoundToNearest = true,
		const bool TrimTrailingZeros = true) noexcept
	{
		if (MaxDigits <= 0 || MaxDigits > 18)
			return 0ULL;

		const int Exponent = ExtractDoubleExponent(InValue);
		if (Exponent >= 52)
			return 0ULL;

		const uint64_t Scale = Pow10U64(MaxDigits);
		uint64_t Result = 0ULL;

		if (Exponent >= 0)
		{
			const int Width = 52 - Exponent;
			const uint64_t FracBits = ExtractDoubleFractionBits(InValue);
			Result = MulShiftRight_U64(FracBits, Scale, Width, RoundToNearest);
		}
		else
		{
			// |x| < 1：完整有效数 = (implicit_1 << 52) + raw_mantissa，相对 2^0 的总右移量为 (52 - Exponent)
			const uint64_t Bits = CastToBit(InValue);
			const uint64_t ExpRaw = (Bits >> 52) & 0x7FFULL;
			const uint64_t RawMantissa = Bits & 0xFFFFFFFFFFFFFULL;
			const uint64_t Significand = ((ExpRaw == 0ULL ? 0ULL : 1ULL) << 52) | RawMantissa;

			const int TotalShift = 52 - Exponent; // > 52
			if (TotalShift >= 128)
				return 0ULL;

			// 先右移到 64 位以内的有效窗口再做乘除，避免 TotalShift 过大
			if (TotalShift < 64)
			{
				Result = MulShiftRight_U64(Significand, Scale, TotalShift, RoundToNearest);
			}
			else
			{
				// TotalShift 在 [64, 127]：先将 Significand * Scale 视作 128 位数，再右移 TotalShift
				const uint64_t a_lo = Significand & 0xFFFFFFFFULL;
				const uint64_t a_hi = Significand >> 32;
				const uint64_t b_lo = Scale & 0xFFFFFFFFULL;
				const uint64_t b_hi = Scale >> 32;

				const uint64_t p0 = a_lo * b_lo;
				const uint64_t p1 = a_lo * b_hi;
				const uint64_t p2 = a_hi * b_lo;
				const uint64_t p3 = a_hi * b_hi;

				const uint64_t mid1 = p1 + (p0 >> 32);
				const uint64_t c1 = (mid1 < p1) ? 1ULL : 0ULL;
				const uint64_t mid = mid1 + p2;
				const uint64_t c2 = (mid < mid1) ? 1ULL : 0ULL;

				const uint64_t lo64 = (mid << 32) | (p0 & 0xFFFFFFFFULL);
				const uint64_t hi64 = p3 + (mid >> 32) + ((c1 + c2) << 32);

				const int s = TotalShift - 64; // 0..63
				if (s == 0)
				{
					const uint64_t rem = (lo64 >> 63) & 0x1ULL;
					Result = hi64 + ((RoundToNearest && rem == 1ULL) ? 1ULL : 0ULL);
				}
				else
				{
					const uint64_t rem = (lo64 >> (s - 1)) & 0x1ULL;
					Result = (hi64 >> s) + ((RoundToNearest && rem == 1ULL) ? 1ULL : 0ULL);
				}
			}
		}

		// 若四舍五入进位到 10^MaxDigits，则小数部分进位溢出，归 0
		if (Result >= Scale)
			return 0ULL;

		if (TrimTrailingZeros)
		{
			while (Result > 0ULL && (Result % 10ULL) == 0ULL)
			{
				Result /= 10ULL;
			}
		}

		return Result;
	}
	
}