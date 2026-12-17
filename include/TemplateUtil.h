#pragma once

#include <xtr1common>

namespace TFUtil::Template
{
	// 查询QueryType是否是BaseTemplate或是子类
	template<typename QueryType, template<typename...> typename BaseTemplate>
	struct TIs_Derived_Of_Template
	{
	private:
		// volatile:该内存/对象可能被外部或并发/硬件以不可见方式修改，
		//	- 禁止将其缓存在寄存器或做冗余读写消除

		template<typename ...Args>
		static std::true_type Test(const volatile BaseTemplate<Args...>*);

		static std::false_type Test(...);

	public:

		static constexpr bool Value =
			decltype(Test(static_cast<const volatile QueryType*>(nullptr)))::value;

	};

	template<typename QueryType, template<typename...> typename BaseTemplate>
	inline constexpr bool TIs_Derived_Of_Template_v =
		TIs_Derived_Of_Template<QueryType, BaseTemplate>::Value;

	// 这只是一个模板探测辅助函数，无实际意义
	template<template<typename...> typename TemplateType, typename ... Args>
	void MatchFunction(const volatile TemplateType<Args...>*) = delete;

	// 利用requires直接探查QueryType是否是BaseTemplate或是子类
	template<typename QueryType, template<typename...> typename BaseTemplate>
	concept CIs_Derived_Of_Template =
		requires(const volatile std::remove_reference_t<QueryType>*InPtr)
	{
		MatchFunction<BaseTemplate>(InPtr);
	};

	template<typename QueryType, template<typename...> typename BaseTemplate>
	inline constexpr bool CIs_Derived_Of_Template_v =
		CIs_Derived_Of_Template<QueryType, BaseTemplate>;
}