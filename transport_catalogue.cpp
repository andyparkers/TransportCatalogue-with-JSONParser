#include "transport_catalogue.h"

using namespace catalogue;

void TransportCatalogue::AddStop(const std::string& stop_name, const Coordinates& cordinates) {
	data_.insert(stop_name);
	std::string_view str = *data_.find(stop_name);
	stops_catalogue_.emplace_back(str, cordinates);
	stops_[str] = &stops_catalogue_.back();
	stop_to_buses_[&stops_catalogue_.back()] = {};
}

void TransportCatalogue::AddRoute(const std::string& route_name,
	const std::vector<std::string>& stops, bool is_ring) {
	data_.insert(route_name);
	std::string_view str = *data_.find(route_name);
	std::vector<std::string_view> to_push;
	for (const auto& stop : stops) {
		to_push.push_back(*data_.find(stop));
	}
	buses_catalogue_.emplace_back(str, to_push, is_ring);
	buses_[str] = &buses_catalogue_.back();
	for (const auto& stop : stops) {
		stop_to_buses_[stops_[*data_.find(stop)]].push_back(&buses_catalogue_.back());
	}
}

void TransportCatalogue::SetDistanceBetweenStops(std::pair<const Stop*, const Stop*> stops, int distance) {
	stops_distance_[stops] = distance;
}

const Stop* TransportCatalogue::GetStop(const std::string& stop_name) const {
	return stops_.at(stop_name);
}

int TransportCatalogue::GetDistanceBetweenStops(const Stop* from, const Stop* to) const {
	return stops_distance_.at(std::make_pair(from, to));
}

bool TransportCatalogue::FindRoute(const std::string& route_name) const {
	return buses_.find(route_name) != buses_.end();
}

bool TransportCatalogue::FindStop(const std::string& route_name) const {
	return stops_.find(route_name) != stops_.end();
}

RouteInfo TransportCatalogue::GetRouteInfo(const std::string& route_name) const {
	std::cout << "First enter GetRouteInfo" << std::endl;
	int stops_quantity = static_cast<int>(buses_.at(route_name)->stops.size());
	std::cout << "Stop size: " << stops_quantity << std::endl;
	double distance = 0.0;
	double old_distance = 0.0;
	double curvature = 1;
	std::unordered_set<std::string_view> unique;
	unique.insert(buses_.at(route_name)->stops[0]);
	double return_distance = 0.0;
	Stop prev_stop = *stops_.at(buses_.at(route_name)->stops[0]);
	for (int i = 1; i < stops_quantity; ++i) {
		unique.insert(buses_.at(route_name)->stops[i]);
		Stop current_stop = *stops_.at(buses_.at(route_name)->stops[i]);
		auto stops_pair = stops_distance_.find(std::make_pair(stops_.at(prev_stop.stop_name), stops_.at(current_stop.stop_name)));
		auto stops_pair_reverse = stops_distance_.find(std::make_pair(stops_.at(current_stop.stop_name), stops_.at(prev_stop.stop_name)));
		if (stops_pair != stops_distance_.end()) {
			distance += stops_pair->second;
		}
		else {
			distance += stops_pair_reverse->second;
		}
		if (stops_pair_reverse != stops_distance_.end()) {
			return_distance += stops_pair_reverse->second;
		}
		else {
			return_distance += stops_pair->second;
		}
		old_distance += std::abs(ComputeDistance(prev_stop.cordinates, current_stop.cordinates));
		prev_stop = current_stop;
	}
	int unique_stops_quantity = static_cast<int>(unique.size());
	int add = 0;
	if (buses_.at(route_name)->is_ring
		&& buses_.at(route_name)->stops[0] != buses_.at(route_name)->stops[stops_quantity - 1]) {
		std::cout << std::abs(ComputeDistance((*stops_.at(buses_.at(route_name)->stops[stops_quantity - 1])).cordinates,
			(*stops_.at(buses_.at(route_name)->stops[0])).cordinates)) << std::endl;
		distance += stops_distance_.find(std::make_pair(stops_.at((*stops_.at(buses_.at(route_name)->stops[0])).stop_name),
			stops_.at((*stops_.at(buses_.at(route_name)->stops[stops_quantity - 1])).stop_name)))->second;
		// add = 1;
	}
	if (buses_.at(route_name)->is_ring
		&& buses_.at(route_name)->stops[0] == buses_.at(route_name)->stops[stops_quantity - 1]) {
		old_distance += std::abs(ComputeDistance((*stops_.at(buses_.at(route_name)->stops[stops_quantity - 1])).cordinates,
			(*stops_.at(buses_.at(route_name)->stops[0])).cordinates));
		//distance += stops_distance_.find(std::make_pair(stops_.at((*stops_.at(buses_.at(route_name)->stops[stops_quantity - 1])).stop_name),
			//stops_.at((*stops_.at(buses_.at(route_name)->stops[0])).stop_name)))->second;
		// add = 1;																																	!!! depricated, need to recheck quantity method !!!
	}
	if (!buses_.at(route_name)->is_ring || (!buses_.at(route_name)->is_ring
		&& stops_.at(buses_.at(route_name)->stops[0]) == stops_.at(buses_.at(route_name)->stops[stops_quantity - 1]))) {
		stops_quantity = stops_quantity * 2 - 1;
		old_distance *= 2;
		distance += return_distance;
	}
	std::cout << "Route name: " << route_name << "stops: " << stops_quantity << std::endl;
	std::cout << "Distance: " << distance << ", old distance: " << old_distance << std::endl;
	curvature = distance / old_distance;
	std::stringstream stream;
	stream << std::fixed << std::setprecision(6) << curvature;
	stream >> curvature;
	curvature = stof(stream.str());
	return { stops_quantity, unique_stops_quantity, distance, curvature };
}

std::set<std::string_view> TransportCatalogue::GetStopInfo(const std::string& stop_name) const {
	std::set<std::string_view> result;
	for (const auto& elem : stop_to_buses_.at(stops_.at(*data_.find(stop_name)))) {
		result.insert(*data_.find(std::string(elem->bus_name)));
	}
	return result;
}