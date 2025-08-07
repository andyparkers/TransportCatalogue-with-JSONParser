#pragma once

#include "transport_catalogue.h"
#include "json.h"

#include <queue>

using namespace std::literals;

class JsonReader {
public:
	JsonReader(catalogue::TransportCatalogue& catalogue)
		: catalogue_(catalogue)
	{

	}

	void ParseQueries(std::istream& in);

	void ParseBaseRequests(json::Node node);

	void ParseStatRequests(json::Node node);

	void PrintJsonAnswers(std::ostream& out);


private:
	catalogue::TransportCatalogue& catalogue_;
	std::map<int, std::pair<std::string, std::string>> stat_requests_;
	std::map<int, json::Dict> answers_;
	std::queue<int> ids_order_;
};

