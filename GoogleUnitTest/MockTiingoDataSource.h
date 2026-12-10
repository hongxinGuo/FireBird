#pragma once

#include <gmock/gmock-function-mocker.h>

#include "TiingoDataSource.h"

namespace testing {
	class CMockTiingoDataSource final : public CTiingoDataSource {
	public:
		MOCK_METHOD((time_point<steady_clock>), GetTickCount, (), (override));
		MOCK_METHOD(bool, GenerateMarketNews, (), (override));
		MOCK_METHOD(bool, GenerateSupportedTickers, (), (override));
		MOCK_METHOD(bool, GenerateFundamentalDefinition, (), (override));
		MOCK_METHOD(bool, GenerateCompanySymbol, (), (override));
		MOCK_METHOD(bool, GenerateCryptoSymbol, (), (override));
		MOCK_METHOD(bool, GenerateStockDailyMeta, (), (override));
		MOCK_METHOD(bool, GenerateIEXTopOfBook, (), (override));
		MOCK_METHOD(bool, GenerateChosenStockDayLine, (), (override));
		MOCK_METHOD(bool, GeneratePriceSnapshot, (), (override));
		MOCK_METHOD(bool, GenerateDayLine, (), (override));
		MOCK_METHOD(bool, GenerateFinancialState, (), (override));
	};

	using CMockTiingoDataSourcePtr = shared_ptr<CMockTiingoDataSource>;
}
