#pragma once

#include "BitMath.h"
#include <iostream>

int main()
{
	const float T1 = -3.1f;

	const double T2 = 444.5;

	std::cout << "float:" << T1 << "\n指数输出:" << TFUtil::BitMath::ExtractFloatExponent(T1)
		<< "\n无符号尾数输出：" << TFUtil::BitMath::ExtractFloatMantissa(T1)
		<< "\n符号位：" << TFUtil::BitMath::ExtractFloatSign(T1)
		<< "\n小数输出：" << TFUtil::BitMath::ExtractDecimalDigits_U64(T1)
		<< std::endl << std::endl;

	std::cout << "double:" << T2 << "\n指数输出:" << TFUtil::BitMath::ExtractDoubleExponent(T2)
		<< "\n无符号尾数输出：" << TFUtil::BitMath::ExtractDoubleMantissa(T2)
		<< "\n符号位：" << TFUtil::BitMath::ExtractDoubleSign(T2)
		<< "\n小数输出：" << TFUtil::BitMath::ExtractDecimalDigits_U64(T2)
		<< std::endl << std::endl;

	std::cout << static_cast<int>(UINT32_MAX) << std::endl;

	return 0;
}