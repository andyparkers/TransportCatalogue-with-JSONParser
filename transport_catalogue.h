#pragma once

#include "geo.h"

#include <deque>
#include <iostream>
#include <set>
#include <string>
#include <tuple>
#include <unordered_map>
#include <unordered_set>
#include <vector>
#include <sstream>
#include <iomanip>

namespace catalogue {
	struct RouteInfo {
		RouteInfo(int stops, int u_stops, double length, double curv)
			: stops_on_route(stops), unique_stops(u_stops),
			route_length(length), curvature(curv)
		{

		}

		int stops_on_route;
		int unique_stops;
		double route_length;
		double curvature;
	};

	struct Stop {
		Stop(std::string_view temp_str, const Coordinates& temp_cordinates)
			: stop_name(temp_str), cordinates(temp_cordinates)
		{

		}
		bool operator==(const Stop& stop) const {
			return stop_name == stop.stop_name && cordinates == stop.cordinates;
		}
		bool operator!=(const Stop& stop) const {
			return !(*this == stop);
		}
		std::string_view stop_name;
		Coordinates cordinates;
	};

	struct Bus {
		Bus(std::string_view temp_str, const std::vector<std::string_view>& temp_stops, bool temp_rounded)
			: bus_name(temp_str), stops(temp_stops), is_ring(temp_rounded)
		{

		}
		std::string_view bus_name;
		std::vector<std::string_view> stops;
		bool is_ring;
	};

	namespace detail {
		struct hash_pair {
			template <class T1, class T2>
			std::size_t operator()(const std::pair<T1, T2>& p) const {
				auto h1 = std::hash<T1>{}(p.first);
				auto h2 = std::hash<T2>{}(p.second);
				return h1 + h2 * 79;
			}
		};
	}

	class TransportCatalogue {
	public:
		void AddRoute(const std::string& route_name, const std::vector<std::string>& stops, bool is_ring);
		void AddStop(const std::string& stop_name, const Coordinates& cordinates);

		void SetDistanceBetweenStops(std::pair<const Stop*, const Stop*> stops, int distance);

		const Stop* GetStop(const std::string& stop_name) const;
		RouteInfo GetRouteInfo(const std::string& route_name) const;
		std::set<std::string_view> GetStopInfo(const std::string& stop_name) const;
		int GetDistanceBetweenStops(const Stop* from, const Stop* to) const;

		bool FindRoute(const std::string& route_name) const;
		bool FindStop(const std::string& route_name) const;

	private:
		std::unordered_map<std::string_view, const Bus*> buses_;
		std::unordered_map<std::string_view, const Stop*> stops_;
		std::unordered_map<const Stop*, std::vector<const Bus*>> stop_to_buses_;
		std::unordered_map<std::pair<const Stop*, const Stop*>, int, detail::hash_pair> stops_distance_;
		std::unordered_set<std::string> data_;
		std::deque<Bus> buses_catalogue_;
		std::deque<Stop> stops_catalogue_;
	};
}