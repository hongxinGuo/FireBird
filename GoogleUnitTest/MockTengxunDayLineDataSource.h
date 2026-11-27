#pragma once

#include <gmock/gmock-function-mocker.h>

#include "TengxunDayLineDataSource.h"

namespace testing {
	class CMockTengxunDayLineDataSource final : public CTengxunDayLineDataSource {
	public:
		MOCK_METHOD(bool, GenerateInquireDayLine, (), (override));
		MOCK_METHOD((time_point<steady_clock>), GetTickCount, (), (override));
	};

	using CMockTengxunDayLineDataSourcePtr = shared_ptr<CMockTengxunDayLineDataSource>;
}
