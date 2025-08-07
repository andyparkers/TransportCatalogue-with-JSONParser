#pragma once

#include <iostream>
#include <sstream>
#include <map>
#include <string>
#include <vector>
#include <variant>
#include <exception>
#include <stack>
#include <algorithm>
#include <unordered_map>

namespace json {

	class Node;
	using Dict = std::map<std::string, Node>;
	using Array = std::vector<Node>;
	using Number = std::variant<int, double>;

	class ParsingError : public std::runtime_error {
	public:
		using runtime_error::runtime_error;
	};

	class Node {
	public:
		using Value = std::variant<std::nullptr_t, Array, Dict, bool, int, double, std::string>;

		Node();
		Node(Array array);
		Node(Dict map);
		Node(int value);
		Node(std::string value);
		Node(double value);
		Node(bool value);
		Node(std::nullptr_t value);
		Node(std::variant<int, double> number);

		bool IsInt() const;
		bool IsDouble() const;
		bool IsPureDouble() const;
		bool IsBool() const;
		bool IsString() const;
		bool IsNull() const;
		bool IsArray() const;
		bool IsMap() const;

		int AsInt() const;
		bool AsBool() const;
		double AsDouble() const;
		const std::string& AsString() const;
		const Array& AsArray() const;
		const Dict& AsMap() const;

		bool operator==(const Node& rhs) const;
		bool operator!=(const Node& rhs) const;

		const Value& GetValue() const {
			return value_;
		}

	private:
		Value value_;
	};

	enum class NodeType {
		NULLPTR,
		ARRAY,
		DICT,
		BOOL,
		INT,
		DOUBLE,
		STRING
	};

	struct NodeTypeResolver {
		NodeType operator()(std::nullptr_t) const {
			return NodeType::NULLPTR;
		}
		NodeType operator()(int value) const {
			(void)value;
			return NodeType::INT;
		}
		NodeType operator()(double value) const {
			(void)value;
			return NodeType::DOUBLE;
		}
		NodeType operator()(bool value) const {
			(void)value;
			return NodeType::BOOL;
		}
		NodeType operator()(const std::string& str) const {
			(void)str;
			return NodeType::STRING;
		}
		NodeType operator()(const Array& array) const {
			(void)array;
			return NodeType::ARRAY;
		}
		NodeType operator()(const Dict& dictionary) const {
			(void)dictionary;
			return NodeType::DICT;
		}
	};

	struct NodeToString {
		std::string operator()(std::nullptr_t) const {
			return "null";
		}
		std::string operator()(int value) const {
			return std::to_string(value);
		}
		std::string operator()(double value) const {
			std::string stringified_double = std::to_string(value);

			for (size_t i = 0; i != stringified_double.size(); ++i) {
				if (stringified_double[stringified_double.size() - i - 1] == '.') {
					return { stringified_double.begin(), stringified_double.end() - i - 1 };
				}

				if (stringified_double[stringified_double.size() - i - 1] != '0') {
					return { stringified_double.begin(), stringified_double.end() - i };
				}
			}

			return stringified_double;
		}
		std::string operator()(bool value) const {
			return value == 1 ? "true" : "false";
		}
		std::string operator()(const std::string& str) const {
			std::string result;
			result.push_back('\"');

			for (const auto& elem : str) {
				switch (elem) {
				case '\\': {
					result.push_back('\\');
					result.push_back('\\');
					break;
				}
				case '\r': {
					result.push_back('\\');
					result.push_back('r');
					break;
				}
				case '\n': {
					result.push_back('\\');
					result.push_back('n');
					break;
				}
				case '\t': {
					result.push_back('\t');
					break;
				}
				case '"': {
					result.push_back('\\');
					result.push_back(elem);
					break;
				}
				default: {
					result.push_back(elem);
					break;
				}
				}
			}

			result.push_back('\"');
			return result;
		}
		std::string operator()(const Array& array) const {
			std::string result = "[";
			bool first = 1;
			for (const auto& elem : array) {
				if (!first) {
					result += ", ";
				}
				result += visit(*this, elem.GetValue());
				first = 0;
			}
			result += "]";
			return result;
		}
		std::string operator()(const Dict& dictionary) const {
			std::string result = "{";
			bool first = 1;
			for (const auto& elem : dictionary) {
				if (!first) {
					result += ", ";
				}
				result += "\"" + elem.first + "\": " + visit(NodeToString(), elem.second.GetValue());
				first = 0;
			}
			result += "}";
			return result;
		}
	};

	class Document {
	public:
		explicit Document(Node root);

		const Node& GetRoot() const;

	private:
		Node root_;
	};

	bool operator==(const json::Document&, const json::Document&);
	bool operator!=(const json::Document&, const json::Document&);

	Document Load(std::istream& input);

	void Print(const Document& doc, std::ostream& output);

}  // namespace json