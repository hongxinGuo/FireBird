#include "pch.h"

#include <gtest/gtest.h>
#include "GeneralCheck.h"

#include "SystemMessage.h"

#include "ContainerTiingoStock.h"
#include "FinnhubInquiryType.h"
#include "TiingoDataSource.h"
#include "WorldMarket.h"
#include "ContainerFinnhubStock.h"
#include "TiingoStock.h"

#include "ProductDummy.h"
#include "ProductTiingoCryptoSymbol.h"
#include "ProductTiingoFinancialState.h"
#include "ProductTiingoFundamentalDefinition.h"
#include "ProductTiingoStockDailyMeta.h"
#include "ProductTiingoStockDayLine.h"
#include "ProductTiingoStockProfile.h"
#include "InaccessibleSymbol.h"
#include "SystemConfiguration.h"
#include "FinnhubStock.h"
#include "TimeConvert.h"

using namespace testing;
using std::make_shared;

namespace FireBirdTest {
	class CTiingoDataSourceTest : public Test {
	protected:
		static void SetUpTestSuite() {
			SCOPED_TRACE("");
			GeneralCheck();
		}

		static void TearDownTestSuite() {
			SCOPED_TRACE("");
			GeneralCheck();
		}

		void SetUp() override {
			SCOPED_TRACE("");
			GeneralCheck();

			m_pTiingoDataSource = make_shared<CTiingoDataSource>();
		}

		void TearDown() override {
			// clearUp

			SCOPED_TRACE("");
			GeneralCheck();
		}

	protected:
		CTiingoDataSourcePtr m_pTiingoDataSource;
	};

	TEST_F(CTiingoDataSourceTest, TestIsUpdateStockSymbol) {
		EXPECT_TRUE(m_pTiingoDataSource->IsUpdateStockSymbol());
		m_pTiingoDataSource->SetUpdateStockSymbol(false);
		EXPECT_FALSE(m_pTiingoDataSource->IsUpdateStockSymbol());
		m_pTiingoDataSource->SetUpdateStockSymbol(true);
		EXPECT_TRUE(m_pTiingoDataSource->IsUpdateStockSymbol());
	}

	TEST_F(CTiingoDataSourceTest, TestIsUpdateCryptoSymbol) {
		EXPECT_TRUE(m_pTiingoDataSource->IsUpdateCryptoSymbol());
		m_pTiingoDataSource->SetUpdateCryptoSymbol(false);
		EXPECT_FALSE(m_pTiingoDataSource->IsUpdateCryptoSymbol());
		m_pTiingoDataSource->SetUpdateCryptoSymbol(true);
		EXPECT_TRUE(m_pTiingoDataSource->IsUpdateCryptoSymbol());
	}

	TEST_F(CTiingoDataSourceTest, TestIsUpdateFinancialState) {
		EXPECT_TRUE(m_pTiingoDataSource->IsUpdateFinancialState());
		m_pTiingoDataSource->SetUpdateFinancialState(false);
		EXPECT_FALSE(m_pTiingoDataSource->IsUpdateFinancialState());
		m_pTiingoDataSource->SetUpdateFinancialState(true);
		EXPECT_TRUE(m_pTiingoDataSource->IsUpdateFinancialState());
	}

	TEST_F(CTiingoDataSourceTest, TestIsUpdateDayLine) {
		EXPECT_FALSE(m_pTiingoDataSource->IsUpdateDayLine());
		m_pTiingoDataSource->SetUpdateDayLine(true);
		EXPECT_TRUE(m_pTiingoDataSource->IsUpdateDayLine());
		m_pTiingoDataSource->SetUpdateDayLine(false);
		EXPECT_FALSE(m_pTiingoDataSource->IsUpdateDayLine());
	}

	TEST_F(CTiingoDataSourceTest, TestIsUpdateChosenStockDayLine2) {
		EXPECT_FALSE(m_pTiingoDataSource->IsUpdateChosenStockDayLine());
		m_pTiingoDataSource->SetUpdateChosenStockDayLine(true);
		EXPECT_TRUE(m_pTiingoDataSource->IsUpdateChosenStockDayLine());
		m_pTiingoDataSource->SetUpdateChosenStockDayLine(false);
		EXPECT_FALSE(m_pTiingoDataSource->IsUpdateChosenStockDayLine());
	}

	TEST_F(CTiingoDataSourceTest, TestGenerateTiingoCompanySymbol) {
		m_pTiingoDataSource->SetUpdateStockSymbol(false);
		EXPECT_EQ(gl_systemConfiguration.GetTiingoFundamentalsMetaUpdateDate(), toLocalDays(19800101));
		EXPECT_FALSE(m_pTiingoDataSource->GenerateCompanySymbol()) << "TiingoCompanySymbol Updated";

		m_pTiingoDataSource->SetUpdateStockSymbol(true);
		m_pTiingoDataSource->SetInquiring(false);
		EXPECT_TRUE(m_pTiingoDataSource->GenerateCompanySymbol());
		EXPECT_TRUE(m_pTiingoDataSource->HaveInquiry());
		const CVirtualWebProductPtr p = m_pTiingoDataSource->GetCurrentProduct();
		EXPECT_EQ(typeid(*p), typeid(CProductTiingoStockProfile));
		EXPECT_TRUE(m_pTiingoDataSource->IsUpdateStockSymbol()) << "此标识需要等处理完数据后方设置";

		// 恢复原状
	}

	TEST_F(CTiingoDataSourceTest, TestGenerateTiingoCryptoSymbol) {
		m_pTiingoDataSource->SetUpdateCryptoSymbol(false);
		EXPECT_FALSE(m_pTiingoDataSource->GenerateCryptoSymbol()) << "TiingoCompanySymbol Updated";

		m_pTiingoDataSource->SetUpdateCryptoSymbol(true);
		m_pTiingoDataSource->SetInquiring(false);
		EXPECT_TRUE(m_pTiingoDataSource->GenerateCryptoSymbol());
		EXPECT_TRUE(m_pTiingoDataSource->HaveInquiry());
		const CVirtualWebProductPtr p = m_pTiingoDataSource->GetCurrentProduct();
		EXPECT_EQ(typeid(*p), typeid(CProductTiingoCryptoSymbol));
		EXPECT_TRUE(m_pTiingoDataSource->IsUpdateStockSymbol()) << "此标识需要等处理完数据后方设置";
	}

	TEST_F(CTiingoDataSourceTest, TestGenerateTiingoFundamentalDefinition) {
		m_pTiingoDataSource->SetUpdateFundamentalDefinition(false);
		EXPECT_FALSE(m_pTiingoDataSource->GenerateFundamentalDefinition()) << "TiingoCompanySymbol Updated";

		m_pTiingoDataSource->SetUpdateFundamentalDefinition(true);
		m_pTiingoDataSource->SetInquiring(false);
		EXPECT_TRUE(m_pTiingoDataSource->GenerateFundamentalDefinition());
		EXPECT_TRUE(m_pTiingoDataSource->HaveInquiry());
		const CVirtualWebProductPtr p = m_pTiingoDataSource->GetCurrentProduct();
		EXPECT_EQ(typeid(*p), typeid(CProductTiingoFundamentalDefinition));
		EXPECT_TRUE(m_pTiingoDataSource->IsUpdateStockSymbol()) << "此标识需要等处理完数据后方设置";
	}

	TEST_F(CTiingoDataSourceTest, TestGenerateTiingoDayLine) {
		CTiingoStockPtr pStock;

		EXPECT_FALSE(gl_systemConfiguration.IsUpdateDB());
		EXPECT_FALSE(m_pTiingoDataSource->IsUpdatePriceSnapshot());

		gl_pWorldMarket->SetSystemReady(true);
		for (size_t i = 0; i < gl_pDataContainerTiingoStock->Size(); i++) {
			pStock = gl_pDataContainerTiingoStock->GetStock(i);
			pStock->SetUpdateDayLine(false);
		}
		gl_pDataContainerTiingoStock->GetStock(1)->SetUpdateDayLine(true);
		gl_pDataContainerTiingoStock->GetStock(2)->SetUpdateDayLine(true);
		m_pTiingoDataSource->SetUpdateDayLine(false);
		EXPECT_FALSE(m_pTiingoDataSource->GenerateDayLine()) << "DayLine Updated";

		m_pTiingoDataSource->SetUpdateDayLine(true);
		m_pTiingoDataSource->SetInquiring(false);
		EXPECT_TRUE(m_pTiingoDataSource->GenerateDayLine());
		EXPECT_TRUE(m_pTiingoDataSource->HaveInquiry());
		//auto lStockIndex = gl_pDataContainerTiingoStock->GetOffset(tiingoSymbol1);
		CVirtualWebProductPtr p = m_pTiingoDataSource->GetCurrentProduct();
		EXPECT_EQ(typeid(*p), typeid(CProductTiingoStockDayLine));
		//EXPECT_EQ(p->GetIndex(), lStockIndex) << "第一个待查询股票位置是第一个股票";
		EXPECT_TRUE(gl_pDataContainerTiingoStock->GetStock(1)->IsUpdateDayLine()) << "待数据处理后方重置此标识";
		EXPECT_TRUE(gl_pDataContainerTiingoStock->GetStock(2)->IsUpdateDayLine());

		gl_pDataContainerTiingoStock->GetStock(1)->SetUpdateDayLine(false);
		m_pTiingoDataSource->SetInquiring(false);
		EXPECT_TRUE(m_pTiingoDataSource->GenerateDayLine());
		//lStockIndex = gl_dataContainerFinnhubStock.GetOffset(tiingoSymbol2);
		p = m_pTiingoDataSource->GetCurrentProduct();
		EXPECT_EQ(typeid(*p), typeid(CProductTiingoStockDayLine));
		//EXPECT_EQ(p->GetIndex(), lStockIndex) << "第二个待查询股票位置是第三个股票";
		EXPECT_TRUE(gl_pDataContainerTiingoStock->GetStock(2)->IsUpdateDayLine()) << "待数据处理后方重置此标识";

		gl_pDataContainerTiingoStock->GetStock(2)->SetUpdateDayLine(false);
		m_pTiingoDataSource->SetInquiring(false);
		EXPECT_FALSE(m_pTiingoDataSource->GenerateDayLine()) << "第三次查询时没有找到待查询的股票";
		EXPECT_FALSE(m_pTiingoDataSource->IsUpdateDayLine()) << "股票都查询完了";
		const string str = gl_systemMessage.PopInformationMessage();
		EXPECT_EQ(str, "2 Tiingo stock dayLine Updated");

		// 恢复原状
		for (size_t i = 0; i < gl_pDataContainerTiingoStock->Size(); i++) {
			pStock = gl_pDataContainerTiingoStock->GetStock(i);
			pStock->SetUpdateDayLine(true);
		}

		for (size_t i = 0; i < gl_pDataContainerFinnhubStock->Size(); i++) {
			auto pStock2 = gl_pDataContainerFinnhubStock->GetItem(i);
			pStock2->SetUpdateDayLine(true);
		}

		gl_systemConfiguration.SetUpdateDB(false);
		EXPECT_TRUE(gl_pWorldMarket->IsMarketTaskEmpty());
		//gl_pWorldMarket->DiscardCurrentMarketTask();
	}

	TEST_F(CTiingoDataSourceTest, TestGenerateTiingoFinancialStatement) {
		CTiingoStockPtr pStock;

		EXPECT_FALSE(gl_systemConfiguration.IsUpdateDB());

		gl_pWorldMarket->SetSystemReady(true);
		for (size_t i = 0; i < gl_pDataContainerTiingoStock->Size(); i++) {
			pStock = gl_pDataContainerTiingoStock->GetStock(i);
			pStock->SetUpdateFinancialState(false);
		}
		gl_pDataContainerTiingoStock->GetStock(1)->SetUpdateFinancialState(true);
		gl_pDataContainerTiingoStock->GetStock(2)->SetUpdateFinancialState(true);
		m_pTiingoDataSource->SetUpdateFinancialState(false);
		EXPECT_FALSE(m_pTiingoDataSource->GenerateFinancialState()) << "FinancialState Updated";

		m_pTiingoDataSource->SetUpdateFinancialState(true);
		m_pTiingoDataSource->SetInquiring(false);
		EXPECT_TRUE(m_pTiingoDataSource->GenerateFinancialState());
		EXPECT_TRUE(m_pTiingoDataSource->HaveInquiry());
		//auto lStockIndex = gl_pDataContainerTiingoStock->GetOffset(tiingoSymbol1);
		CVirtualWebProductPtr p = m_pTiingoDataSource->GetCurrentProduct();
		EXPECT_EQ(typeid(*p), typeid(CProductTiingoFinancialState));
		//EXPECT_EQ(p->GetIndex(), lStockIndex) << "第一个待查询股票位置是第一个股票";
		EXPECT_TRUE(gl_pDataContainerTiingoStock->GetStock(1)->IsUpdateFinancialState()) << "待数据处理后方重置此标识";
		EXPECT_TRUE(gl_pDataContainerTiingoStock->GetStock(2)->IsUpdateFinancialState());

		gl_pDataContainerTiingoStock->GetStock(1)->SetUpdateFinancialState(false);
		m_pTiingoDataSource->SetInquiring(false);
		EXPECT_TRUE(m_pTiingoDataSource->GenerateFinancialState());
		//lStockIndex = gl_dataContainerFinnhubStock.GetOffset(tiingoSymbol2);
		p = m_pTiingoDataSource->GetCurrentProduct();
		EXPECT_EQ(typeid(*p), typeid(CProductTiingoFinancialState));
		//EXPECT_EQ(p->GetIndex(), lStockIndex) << "第二个待查询股票位置是第三个股票";
		EXPECT_TRUE(gl_pDataContainerTiingoStock->GetStock(2)->IsUpdateFinancialState()) << "待数据处理后方重置此标识";

		gl_pDataContainerTiingoStock->GetStock(2)->SetUpdateFinancialState(false);
		m_pTiingoDataSource->SetInquiring(false);
		EXPECT_FALSE(m_pTiingoDataSource->GenerateFinancialState()) << "第三次查询时没有找到待查询的股票";
		EXPECT_FALSE(m_pTiingoDataSource->IsUpdateFinancialState()) << "股票都查询完了";
		const string str = gl_systemMessage.PopInformationMessage();
		EXPECT_EQ(str, "Tiingo financial statements Updated");

		// 恢复原状
		for (size_t i = 0; i < gl_pDataContainerTiingoStock->Size(); i++) {
			pStock = gl_pDataContainerTiingoStock->GetStock(i);
			pStock->SetUpdateFinancialState(true);
		}

		gl_systemConfiguration.SetUpdateDB(false);
	}
}
