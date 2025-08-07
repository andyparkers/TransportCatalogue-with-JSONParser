#include "json.h"

using namespace std;

namespace json {

	namespace {

		Node LoadNode(istream& input);

		bool IsEscapedChar(char c) {
			return c == ' ' || c == '\r' || c == '\n' || c == '\t';
		}

		std::string CuttedStringView(std::string& str) {
			auto begin = str.begin();
			auto end = str.end();

			if (begin >= end) {
				return "";
			}

			for (; begin != end; ++begin) {
				if (!IsEscapedChar(*begin)) {
					break;
				}
			}

			for (; begin != end;) {
				if (!IsEscapedChar(*(end - 1))) {
					break;
				}
				--end;
			}
			return std::string(begin, end);
		}

		Node LoadBool(istream& input) {
			string data;
			getline(input, data);
			data = CuttedStringView(data);
			if (data == "true") {
				return Node(true);
			}
			else if (data == "false") {
				return Node(false);
			}
			else {
				throw json::ParsingError("");
			}
			return Node();
		}

		static std::unordered_map<char, char> open_to_close_bracket = {
				{'{', '}'},
				{'[', ']'},
				{'"', '"'},
		};

		json::Array LoadArray(istream& input) {
			vector<string> lexems;
			auto cur_lexem = istreambuf_iterator<char>(input);
			auto end = istreambuf_iterator<char>();
			string cur_lex;
			json::Array result;
			std::stack<char> brackets;
			brackets.push('[');

			while (true) {
				if (cur_lexem == end) {
					throw json::ParsingError("Have not close bracket");
				}

				if (*cur_lexem == '"' || *cur_lexem == '[' || *cur_lexem == '{') {
					brackets.push(*cur_lexem);
				}

				if (brackets.size() && (*cur_lexem == '"' || *cur_lexem == ']' || *cur_lexem == '}')) {
					if (open_to_close_bracket.at(brackets.top()) != *cur_lexem) {
						throw json::ParsingError("Close brackets is not matched with open!!!"s);
					}
					brackets.pop();
				}

				if ((*cur_lexem == ',' && (brackets.size() == 1)) || (brackets.empty() && *cur_lexem == ']')) {
					if (CuttedStringView(cur_lex).size()) {
						lexems.push_back(cur_lex);
					}
					cur_lex.clear();
				}

				else {
					cur_lex += *cur_lexem;
				}
				if (*cur_lexem == ']' && brackets.empty()) {
					++cur_lexem;
					break;
				}
				++cur_lexem;
			}
			for (const string& lex : lexems) {
				auto arr_node_stream = istringstream(lex);
				result.push_back(LoadNode(arr_node_stream));
			}

			return result;
		}

		Number LoadNumber(std::istream& input) {
			using namespace std::literals;

			std::string parsed_num;

			auto read_char = [&parsed_num, &input] {
				parsed_num += static_cast<char>(input.get());
				if (!input) {
					throw ParsingError("Failed to read number from stream"s);
				}
			};

			auto read_digits = [&input, read_char] {
				if (!std::isdigit(input.peek())) {
					throw ParsingError("A digit is expected"s);
				}
				while (std::isdigit(input.peek())) {
					read_char();
				}
			};

			if (input.peek() == '-') {
				read_char();
			}
			if (input.peek() == '0') {
				read_char();
			}
			else {
				read_digits();
			}

			bool is_int = true;
			if (input.peek() == '.') {
				read_char();
				read_digits();
				is_int = false;
			}

			if (int ch = input.peek(); ch == 'e' || ch == 'E') {
				read_char();
				if (ch = input.peek(); ch == '+' || ch == '-') {
					read_char();
				}
				read_digits();
				is_int = false;
			}

			try {
				if (is_int) {
					try {
						return std::stoi(parsed_num);
					}
					catch (...)
					{

					}
				}
				return std::stod(parsed_num);
			}
			catch (...) {
				throw ParsingError("Failed to convert "s + parsed_num + " to number"s);
			}
		}


		std::string LoadString(std::istream& input) {
			using namespace std::literals;

			auto it = std::istreambuf_iterator<char>(input);
			auto end = std::istreambuf_iterator<char>();
			std::string s;
			while (true) {
				if (it == end) {
					throw ParsingError("String parsing error");
				}
				const char ch = *it;
				if (ch == '"') {
					++it;
					break;
				}
				else if (ch == '\\') {
					++it;
					if (it == end) {
						throw ParsingError("String parsing error");
					}
					const char escaped_char = *(it);
					switch (escaped_char) {
					case 'n':
						s.push_back('\n');
						break;
					case 't':
						s.push_back('\t');
						break;
					case 'r':
						s.push_back('\r');
						break;
					case '"':
						s.push_back('"');
						break;
					case '\\':
						s.push_back('\\');
						break;
					default:
						throw ParsingError("Unrecognized escape sequence \\"s + escaped_char);
					}
				}
				else if (ch == '\n' || ch == '\r') {
					throw ParsingError("Unexpected end of line"s);
				}
				else {
					s.push_back(ch);
				}
				++it;
			}

			return s;
		}

		Node LoadNull(istream& input) {
			std::string result;
			getline(input, result);
			result = CuttedStringView(result);
			if (result != "null") {
				throw json::ParsingError("");
			}
			return nullptr;
		}

		json::Dict LoadDict(istream& input) {
			vector<pair<string, string>> lexems;
			auto cur_lexem = istreambuf_iterator<char>(input);
			auto end = istreambuf_iterator<char>();
			pair<string, string> cur_pair;
			json::Dict result;
			char c;
			input >> c;
			if (c == '}') {
				return result;
			}
			input.putback(c);
			stack<char> brackets;
			brackets.push('{');

			bool is_key_entered{ true };

			while (true) {
				if (cur_lexem == end) {
					throw json::ParsingError("Have not close bracket");
				}

				if (*cur_lexem == '"' || *cur_lexem == '[' || *cur_lexem == '{') {
					brackets.push(*cur_lexem);
				}

				if (brackets.size() && (*cur_lexem == '"' || *cur_lexem == ']' || *cur_lexem == '}')) {
					if (open_to_close_bracket.at(brackets.top()) != *cur_lexem) {
						throw json::ParsingError("Close brackets is not matched with open!!!"s);
					}
					brackets.pop();
				}

				if (((brackets.size() == 1) && (*cur_lexem == ':' || *cur_lexem == ',')) || ((*cur_lexem == '}') && brackets.empty())) {
					if (*cur_lexem == ':') {
						is_key_entered = false;
					}
					else {
						lexems.push_back(cur_pair);
						cur_pair = {};
						is_key_entered = true;
					}
				}
				else {
					if (is_key_entered) {
						cur_pair.first += *cur_lexem;
					}
					else {
						cur_pair.second += *cur_lexem;
					}
				}
				if (*cur_lexem == '}' && brackets.empty()) {
					++cur_lexem;
					break;
				}
				++cur_lexem;
			}

			for (auto& [key, value] : lexems) {
				auto arr_node_stream = istringstream(value);

				auto cleared = CuttedStringView(key);
				result[string{ cleared.begin() + 1, cleared.end() - 1 }] = LoadNode(arr_node_stream);
			}

			return result;
		}

		Node LoadNode(istream& input) {
			char c;
			input >> c;

			if (c == '[') {
				return LoadArray(input);
			}
			else if (c == '{') {
				return LoadDict(input);
			}
			else if (c == '"') {
				return LoadString(input);
			}
			else if (c == 'n') {
				input.putback(c);
				return LoadNull(input);
			}
			else if (c == 'f' || c == 't') {
				input.putback(c);
				return LoadBool(input);
			}
			else if (c == '0' || c == '-' || (c >= '1' && c <= '9')) {
				input.putback(c);
				return LoadNumber(input);
			}
			else {
				throw json::ParsingError("");
			}
		}

	}  // namespace

	Node::Node()
		: Node(nullptr)
	{

	}

	Node::Node(double value)
		: value_(value)
	{

	}
	Node::Node(bool value)
		: value_(value)
	{

	}
	Node::Node(nullptr_t value)
		: value_(value)
	{

	}

	Node::Node(Array array)
		: value_(move(array)) {
	}

	Node::Node(Dict map)
		: value_(move(map)) {
	}

	Node::Node(int value)
		: value_(value) {
	}

	Node::Node(string value)
		: value_(move(value)) {
	}

	Node::Node(std::variant<int, double> number) {

		if (number.index() == std::variant<int, double>{33}.index()) {
			value_ = get<int>(number);
		}
		else {
			value_ = get<double>(number);
		}
	}

	bool Node::IsInt() const {
		return std::visit(NodeTypeResolver(), value_) == NodeType::INT;
	}

	bool Node::IsDouble() const { // ���������� true, ���� � Node �������� int ���� double.
		return std::visit(NodeTypeResolver(), value_) == NodeType::INT
			|| std::visit(NodeTypeResolver(), value_) == NodeType::DOUBLE;
	}

	bool Node::IsPureDouble() const { // ���������� true, ���� � Node �������� double.
		return std::visit(NodeTypeResolver(), value_) == NodeType::DOUBLE;
	}

	bool Node::IsBool() const {
		return std::visit(NodeTypeResolver(), value_) == NodeType::BOOL;
	}

	bool Node::IsString() const {
		return std::visit(NodeTypeResolver(), value_) == NodeType::STRING;
	}

	bool Node::IsNull() const {
		return std::visit(NodeTypeResolver(), value_) == NodeType::NULLPTR;
	}

	bool Node::IsArray() const {
		return std::visit(NodeTypeResolver(), value_) == NodeType::ARRAY;
	}

	bool Node::IsMap() const {
		return std::visit(NodeTypeResolver(), value_) == NodeType::DICT;
	}

	int Node::AsInt() const {
		if (!IsInt()) {
			throw std::logic_error("Node doesn't contain int.");
		}
		return std::get<int>(value_);
	}

	bool Node::AsBool() const {
		if (!IsBool()) {
			throw std::logic_error("Node doesn't contain int.");
		}
		return std::get<bool>(value_);
	}

	double Node::AsDouble() const {
		if (!IsDouble() && !IsInt()) {
			throw std::logic_error("Node doesn't contain int.");
		}
		if (IsInt()) {
			return static_cast<double>(get<int>(value_));
		}
		return std::get<double>(value_);
	}

	const string& Node::AsString() const {
		if (!IsString()) {
			throw std::logic_error("Node doesn't contain int.");
		}
		return std::get<std::string>(value_);
	}

	const Array& Node::AsArray() const {
		if (!IsArray()) {
			throw std::logic_error("Node doesn't contain int.");
		}
		return std::get<Array>(value_);
	}

	const Dict& Node::AsMap() const {
		if (!IsMap()) {
			throw std::logic_error("Node doesn't contain int.");
		}
		return std::get<Dict>(value_);
	}

	bool Node::operator==(const Node& rhs) const {
		if (GetValue().index() != rhs.GetValue().index()) {
			return false;
		}
		if (IsInt()) {
			return AsInt() == rhs.AsInt();
		}
		else if (IsDouble()) {
			return AsDouble() == rhs.AsDouble();
		}
		else if (IsPureDouble()) {
			return AsDouble() == rhs.AsDouble();
		}
		else if (IsBool()) {
			return AsBool() == rhs.AsBool();
		}
		else if (IsString()) {
			return AsString() == rhs.AsString();
		}
		else if (IsNull()) {
			return true;                                //check one more time
		}
		else if (IsArray()) {
			return AsArray() == rhs.AsArray();
		}
		else if (IsMap()) {
			return AsMap() == rhs.AsMap();
		}
		return false;
	}

	bool Node::operator!=(const Node& rhs) const {
		return !(*this == rhs);
	}


	Document::Document(Node root)
		: root_(move(root)) {
	}

	const Node& Document::GetRoot() const {
		return root_;
	}

	Document Load(istream& input) {
		return Document{ LoadNode(input) };
	}

	void Print(const Document& doc, std::ostream& output) {
		output << std::visit(NodeToString(), doc.GetRoot().GetValue());
	}

	bool operator==(const json::Document& lhs, const json::Document& rhs) {
		return lhs.GetRoot() == rhs.GetRoot();
	}

	bool operator!=(const json::Document& lhs, const json::Document& rhs) {
		return !(lhs == rhs);
	}

}  // namespace json