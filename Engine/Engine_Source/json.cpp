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
	itemStack.emplace("", Object{});
	// Skipping first char, which is opening '{'
	// Skipping second char too, which is the opening '"'
	sourceView.remove_prefix(2);

	bool isArray{ false };

	while (!itemStack.empty()) {
		// Needs to be outside
		std::string name;
		// Name parsing skipped if parsing arrays
		if (!isArray) {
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
		}

		// Add empty object/array checks
		// If it is a nested object
		if (sourceView[0] == '{') {
			// create new object
			itemStack.emplace(std::move(name), Object{});
			// Skip the {"
			sourceView.remove_prefix(2);
			isArray = false;
			continue;
		}
		// If it is an array
		else if (sourceView[0] == '[') {
			itemStack.emplace(std::move(name), ValueArray{});
			// Skip the [ 
			sourceView.remove_prefix(1);
			isArray = true;
			continue;
		}
		// Just a normal value
		else {
			if (isArray) std::get<ValueArray>(itemStack.top().object).emplace_back(parseValue(sourceView));
			else std::get<Object>(itemStack.top().object).AddValue(name, parseValue(sourceView));

			// check if its a }/], if } pop top object and add it as object
			// to the lower object. Else pop top array and do the same..?
			if (sourceView[0] == ',') {
				sourceView.remove_prefix(1);
				continue;
			}
			// wonder if i can make my code here cleaner...
			// Need to fix later on for cases where this is layered, like double array ends ]]
			if (sourceView[0] == '}') {
				Object newObject = std::move(std::get<Object>(itemStack.top().object));
				std::string newName = itemStack.top().name;

				itemStack.pop();

				if (itemStack.empty()) baseObject = std::move(newObject);
				else {
					isArray = std::holds_alternative<ValueArray>(itemStack.top().object);

					if (isArray) std::get<ValueArray>(itemStack.top().object).emplace_back(std::make_unique<Object>(std::move(newObject)));
					else std::get<Object>(itemStack.top().object).AddObject(newName, std::move(newObject));
				}
			}
			else if (sourceView[0] == ']') {
				Value array = std::move(std::get<ValueArray>(itemStack.top().object));
				std::string newName = itemStack.top().name;

				itemStack.pop();

				if (itemStack.empty()) baseObject.AddValue(name, std::move(array));
				else {
					isArray = std::holds_alternative<ValueArray>(itemStack.top().object);

					if (isArray) std::get<ValueArray>(itemStack.top().object).emplace_back(array);
					else std::get<Object>(itemStack.top().object).AddValue(newName, std::move(array));
				}

			}
			else {
				// ...??
			}
			
			// Remove the }/]
			// Maybe a do while loop? to check for cases like ]}]
			sourceView.remove_prefix(1);
		}


	}
}