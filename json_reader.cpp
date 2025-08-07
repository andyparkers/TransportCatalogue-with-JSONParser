#include "json_reader.h"

void JsonReader::PrintJsonAnswers(std::ostream& out) {
	out << "[" << std::endl;
	if (!ids_order_.empty()) {
		bool first = 1;

		while (!ids_order_.empty()) {
			if (!first) {
				out << "," << std::endl;
			}
			json::Print(json::Document{ answers_[ids_order_.front()] }, out);
			ids_order_.pop();
			first = 0;
		}
		out << std::endl;
	}
	out << "]" << std::endl;
}


void JsonReader::ParseBaseRequests(json::Node node) {
	for (const json::Node& elem : std::get<json::Array>(node.GetValue())) {					// fill map with base requests info, such as TYPE, NAME, ID
		std::string type = std::get<json::Dict>(elem.GetValue()).at("type").AsString();
		std::string name = std::get<json::Dict>(elem.GetValue()).at("name").AsString();
		if (type == "Stop") {
			catalogue::Coordinates cordinates = {
				std::get<json::Dict>(elem.GetValue()).at("latitude").AsDouble(),
				std::get<json::Dict>(elem.GetValue()).at("longitude").AsDouble()
			};
			catalogue_.AddStop(name, cordinates);
		}
	}
	for (const json::Node& elem : std::get<json::Array>(node.GetValue())) {					// fill map with base requests info, such as TYPE, NAME, ID
		std::string type = std::get<json::Dict>(elem.GetValue()).at("type").AsString();
		std::string name = std::get<json::Dict>(elem.GetValue()).at("name").AsString();
		if (type == "Stop") {
			// if (std::get<json::Dict>(elem.GetValue()).at("road_distances").IsMap()) {
			for (const auto& [key, value] : std::get<json::Dict>(elem.GetValue()).at("road_distances").AsMap()) {
				catalogue_.SetDistanceBetweenStops(std::make_pair(catalogue_.GetStop(key), catalogue_.GetStop(name)), std::get<int>(value.GetValue()));
			};
			//}
		}
	}
	for (const json::Node& elem : std::get<json::Array>(node.GetValue())) {					// fill map with base requests info, such as TYPE, NAME, ID
		std::string type = std::get<json::Dict>(elem.GetValue()).at("type").AsString();
		std::string name = std::get<json::Dict>(elem.GetValue()).at("name").AsString();
		if (type == "Bus") {
			std::vector<std::string> stops;
			for (const auto& stop : std::get<json::Dict>(elem.GetValue()).at("stops").AsArray()) {
				stops.push_back(std::get<std::string>(stop.GetValue()));
			}
			bool is_rounded = std::get<json::Dict>(elem.GetValue()).at("is_roundtrip").AsBool();
			// std::cout << name << ": " << is_rounded << "stops count: " << stops.size() << std::endl;					input data is CORRECT
			catalogue_.AddRoute(name, stops, is_rounded);
		}
	}
}

void JsonReader::ParseStatRequests(json::Node node) {
	for (const json::Node& elem : std::get<json::Array>(node.GetValue())) {					// fill map with stat requests info, such as TYPE, NAME, ID
		int id = std::get<json::Dict>(elem.GetValue()).at("id").AsInt();
		ids_order_.push(id);
		std::string type = std::get<json::Dict>(elem.GetValue()).at("type").AsString();
		std::string name = std::get<json::Dict>(elem.GetValue()).at("name").AsString();
		stat_requests_[id] = std::make_pair(type, name);
	}
	for (const auto& [key, value] : stat_requests_) {												// get answers to requests and fill answers map with them			// answers map contains Node{request_id, Dict}
		std::cout << key << std::endl;
		if (value.first == "Stop") {																// avoid empty answers, print "not_found" in this case
			if (!catalogue_.FindStop(value.second)) {
				answers_[key] = json::Dict{ {"request_id", key}, {"error_message", "not found"s} };	// make answer in JSON data format
			}
			else {
				json::Array array;
				for (const auto& str : catalogue_.GetStopInfo(value.second)) {
					array.push_back(json::Node(std::string{str}));
				}
				answers_[key] = json::Dict{ {"request_id", key}, {"buses", array}  };               // make answer in JSON data format
			}
		}
		else if (value.first == "Bus") {
			if (catalogue_.FindRoute(value.second) == 0) {												// avoid empty answers, print "not_found" in this case
				answers_[key] = json::Dict{ {"request_id", key}, {"error_message", "not found"s} };	// make answer in JSON data format
			}
			else {
				catalogue::RouteInfo route = catalogue_.GetRouteInfo(value.second);
				answers_[key] = json::Dict{ {"curvature", route.curvature}, {"request_id", key}		// make answer in JSON data format
			, {"route_length", json::Node(static_cast<int>(route.route_length))}, {"stop_count", route.stops_on_route}
			, {"unique_stop_count", route.unique_stops}
				};
			}
		}
	}
}


void JsonReader::ParseQueries(std::istream& in) {
	json::Document document(json::Load(in));
	ParseBaseRequests(json::Node{ document.GetRoot().AsMap().at("base_requests") });
	ParseStatRequests(json::Node{ document.GetRoot().AsMap().at("stat_requests") });
}
