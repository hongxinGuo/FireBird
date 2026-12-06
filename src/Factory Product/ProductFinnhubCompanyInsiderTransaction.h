#pragma once

#include "ProductFinnhub.h"

#include "InsiderTransaction.h"

using std::shared_ptr;
using std::vector;

class CProductFinnhubCompanyInsiderTransaction final : public CProductFinnhub {
public:
	CProductFinnhubCompanyInsiderTransaction();
	~CProductFinnhubCompanyInsiderTransaction() override = default;

	void InquireData(std::stop_token st) override; // default do nothing
	void WebStatusCheck(cpr::Response& r) override;
	cpr::Parameters CreateParameters() override;
	void UpdateSystemStatus() override;
	CInsiderTransactionsPtr Parse(const string& text);
};

using CFinnhubCompanyInsiderTransactionPtr = shared_ptr<CProductFinnhubCompanyInsiderTransaction>;
