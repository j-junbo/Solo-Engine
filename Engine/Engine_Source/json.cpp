#include "json.h"
#include <stack>

namespace {
	const std::string escapeSequence = "ntvbrfa\\\'\"\?0";
}

Json::Value* Json::Object::GetValue(const std::string& key) {
	if (storage.find(key) == storage.end()) return nullptr;
	return &storage.at(key);
}

Json::Object* Json::Object::GetObject(const std::string& key) {
	Value* val = GetValue(key);
	if (!val) return nullptr;
	if (ObjectPtr* pointer = val->GetType<ObjectPtr>()) {
		if (*pointer) {
			return (*pointer).get();
		}
		else return nullptr;
	}
	else return nullptr;
}

void Json::Object::AddValue(const std::string& key, Value&& val) {
	storage[key] = std::move(val);
}

void Json::Object::AddObject(const std::string& key, Object&& obj) {
	storage[key] = std::make_unique<Object>(std::move(obj));
}

void Json::Object::RemoveItem(const std::string& key) {
	storage.erase(key);
}

Json::Json(const std::string& source) { Parse(source); }

// Because this is assuming a compressed string, this would
// then also assume there are no "decorartive" whitespace
void Json::Parse(const std::string& source) {

	std::string_view sourceView(source);
	std::stack<Item> itemStack;
	itemStack.emplace("");
	// Skipping first char, which is opening '{'
	// Skipping second char too, which is the opening '"'
	sourceView.remove_prefix(2);

	while (!itemStack.empty()) {
		std::string name;
		size_t index{};
		for (; index < sourceView.size(); index++) {
			// End of the name
			if (sourceView[index] == '\"') {
				break;
			}
			// If the char is '\', grab next char immediately
			// to see what escape sequence it is. If it's an
			// invalid sequence then uh, nothing happens.
			else if (sourceView[index] == '\\') {
				index++;
				
				// reference:
				// escapeSequence = "ntvbrfa\\\'\"\?0";
				switch (sourceView[index]) {
				case 'n':  name.push_back('\n'); break;
				case 't':  name.push_back('\t'); break;
				case 'v':  name.push_back('\v'); break;
				case 'b':  name.push_back('\b'); break;
				case 'r':  name.push_back('\r'); break;
				case 'f':  name.push_back('\f'); break;
				case 'a':  name.push_back('\a'); break;
				case '\\': name.push_back('\\'); break;
				case '\'': name.push_back('\''); break;
				case '\"': name.push_back('\"'); break;
				case '\?': name.push_back('\?'); break;
				case '0':  name.push_back('\0'); break;	// but why??
				default:						 break; // do nothing
				}

			}
			else {
				name.push_back(sourceView[index]);
			}
		}

		// Removing the found name, the ending ", and the : that follows
		sourceView.remove_prefix(index + 2);
		index = 0;

		// If it is a nested object
		if (sourceView[0] == '{') {
			// create new object
			itemStack.emplace(std::move(name));
			// Skip the {"
			sourceView.remove_prefix(2);
			continue;
		}
		// If it is an array
		else if (sourceView[0] == '[') {
			// unsure how to handle this...
			// maybe item should support array case?
		}
		// Just a normal value
		else {

			// check if its a , or "
		}


	}
}