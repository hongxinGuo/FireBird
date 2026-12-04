///////////////////////////////////////////////////////////////////////////
///
/// Alpaca股票日线申请接受处理
///
/// 当网络
///
///
///
///
//////////////////////////////////////////////////////////////////////////
#include "pch.h"

#include "ProductAlpacaStockSymbol.h"
#include "AlpacaDataSource.h"
#include "AlpacaStock.h"
#include "SystemData.h"
#include "SystemMessage.h"
#include "ContainerAlpacaStockSymbol.h"
#include "log.h"

#include <cpr/cpr.h>

using namespace std;

namespace {
	struct Symbol {
		string classes;
		string exchange;
		string symbol;
		string name;
		string status;
		bool tradable;
	};

	void from_json(const nlohmann::json& j, Symbol& b) {
		j.at("class").get_to(b.classes);
		j.at("exchange").get_to(b.exchange);
		j.at("symbol").get_to(b.symbol);
		j.at("name").get_to(b.name);
		j.at("status").get_to(b.status);
		j.at("tradable").get_to(b.tradable);
	}
}

CProductAlpacaStockSymbol::CProductAlpacaStockSymbol() {
	m_strInquiryFunction = "https://paper-api.alpaca.markets/v2/assets?";
}

////////////////////////////////////////////////////////////////////////////////////////////////////////
///
/// <summary>
/// 
/// </summary>
/// 
/// 使用cpr库，由本函数申请网络数据。注意：此函数只在使用cpr库时才会被调用。
/// 
/// 
////////////////////////////////////////////////////////////////////////////////////////////////////////
void CProductAlpacaStockSymbol::InquireData(std::stop_token st) {
	shared_ptr<vector<CAlpacaStockPtr>> pvStock = make_shared<vector<CAlpacaStockPtr>>();
	shared_ptr<vector<string>> pInquiry = CreateMessage();

	auto inquireStrings = CreateMessage();
	ABSL_DCHECK(inquireStrings->size() == 1);
	m_r = cpr::Get(cpr::Url{ inquireStrings->at(0) }, gl_pAlpacaDataSource->GetHeader(),
	               cpr::Timeout{ 600000 },       // 600s
	               cpr::ConnectTimeout{ 600000 }, // 600s
	               cpr::ProgressCallback([st](cpr::cpr_off_t downloadTotal, cpr::cpr_off_t downloadNow, cpr::cpr_off_t uploadTotal, cpr::cpr_off_t uploadNow, intptr_t userdata) {
		               gl_pAlpacaDataSource->SetDownLoadNow(static_cast<int>(downloadNow));
		               return !st.stop_requested();
	               })
	);

	if (IsWebError()) {
		WebStatusCheck(m_r);
		return;
	}

	pvStock = Parse(m_r.text);

	std::ranges::sort(*pvStock, [](const CAlpacaStockPtr& a, const CAlpacaStockPtr& b) {
		return a->GetSymbol() < b->GetSymbol();
	});
	for (const auto& pStock : *pvStock) {
		if (!gl_pDataContainerAlpacaStockSymbol->IsSymbol(pStock->GetSymbol())) { // 新代码
			pStock->SetUpdateProfileDB(true);
			pStock->SetNewStock(true);
			gl_pDataContainerAlpacaStockSymbol->Add(pStock); // 存储新代码
		}
	}
}

void CProductAlpacaStockSymbol::WebStatusCheck(cpr::Response& r) {
	switch (r.status_code) {
	case 0:
		ReportWebError();
		break;
	case 400: // one of request parameters is invalid.See the return message for detail.
		ReportWebError();
		break;
	case 401: // Authentication headers are missing or invalid.
	case 403: // The requested resource is forbidden.
		ReportWebError();
		break;
	case 429: // Too many requests.You hit the rate limit.
		ReportWebError();
		break;
	case 500: // Internal server error.
		ReportWebError();
		break;
	default: // unknown problem
		ReportWebError();
		break;
	}
}

void CProductAlpacaStockSymbol::UpdateSystemStatus() {
	if (!IsWebError()) {
		gl_systemMessage.PushInformationMessage("Alpaca Trading asset updated");
		gl_pAlpacaDataSource->SetUpdateTradingAsset(false);
	}
}

///////////////////////////////////////////////////////////////////////////////////////////
///
/// 
///
///////////////////////////////////////////////////////////////////////////////////////////
shared_ptr<std::vector<std::string>> CProductAlpacaStockSymbol::CreateMessage() {
	shared_ptr<vector<string>> pInquiry = make_shared<vector<string>>();
	string sParam = "status=active";
	pInquiry->push_back(m_strInquiryFunction + sParam);
	return pInquiry;
}

//////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
///
/// 
/// [
/// {
///	"id": "631be973-b807-4344-a470-829a83f7ff2e",
///		"class" : "us_equity",
///		"exchange" : "OTC",
///		"symbol" : "ILLMF",
///		"name" : "Illumin Holdings Inc. Common Stock (Canada)",
///		"status" : "active",
///		"tradable" : false,
///		"marginable" : false,
///		"maintenance_margin_requirement" : 100,
///		"margin_requirement_long" : "100",
///		"margin_requirement_short" : "100",
///		"shortable" : false,
///		"easy_to_borrow" : false,
///		"borrow_status" : "hard_to_borrow",
///		"fractionable" : false,
///		"attributes" : []
/// },
///	{
///		"id": "d2e2e46f-5bd9-4551-9bb6-466320a3ca89",
///		"class" : "us_equity",
///		"exchange" : "OTC",
///		"symbol" : "NBSTW",
///		"name" : "NEWBURY STR ACQUISITION CORP Warrant   04/30/2028",
///		"status" : "active",
///		"tradable" : false,
///		"marginable" : false,
///		"maintenance_margin_requirement" : 100,
///		"margin_requirement_long" : "100",
///		"margin_requirement_short" : "100",
///		"shortable" : false,
///		"easy_to_borrow" : false,
///		"borrow_status" : "hard_to_borrow",
///		"fractionable" : false,
///		"attributes" : []
///	},
///	]
/// 
///////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
shared_ptr<vector<CAlpacaStockPtr>> CProductAlpacaStockSymbol::Parse(const string& text) {
	shared_ptr<vector<CAlpacaStockPtr>> pvStock = make_shared<vector<CAlpacaStockPtr>>();
	pvStock->reserve(20000); // 目前alpaca股票代码总数为15000左右，预留空间以减少内存重新分配次数.
	nlohmannJson j = nlohmann::json::parse(text, nullptr, false);
	if (j.is_discarded()) {
		gl_systemMessage.PushErrorMessage("Alpaca asset parse failed: invalid JSON");
		return pvStock;
	}
	if (!j.is_array()) {
		gl_systemMessage.PushErrorMessage("Alpaca asset parse failed: expected JSON array");
		return pvStock;
	}

	for (const auto& item : j) {
		try {
			Symbol s;
			item.get_to(s); // uses local from_json to populate Symbol

			auto pStock = std::make_shared<CAlpacaStock>();
			pStock->SetSymbol(s.symbol);
			pStock->SetDisplaySymbol(s.name);
			pStock->SetExchange(s.exchange);
			pvStock->push_back(pStock);
		} catch (const std::exception& ex) {
			std::string msg = std::format("Alpaca asset parse exception: {}", ex.what());
			gl_dailyWebLogger->info("{}", msg);
			gl_systemMessage.PushErrorMessage(msg);
		} catch (...) {
			gl_dailyWebLogger->info("Alpaca asset parse unknown exception");
			gl_systemMessage.PushErrorMessage("Alpaca asset parse unknown exception");
		}
	}
	return pvStock;
}
