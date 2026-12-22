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

void Json::AddToTop::operator()(const std::string& name, Value&& value) {
	if (isArray) std::get<ValueArray>(itemStack.top().object).emplace_back(std::move(value));
	else std::get<Object>(itemStack.top().object).AddValue(name, std::move(value));
}

void Json::AddToTop::operator()(const std::string& name, Object&& object) {
	if (isArray) std::get<ValueArray>(itemStack.top().object).emplace_back(std::make_unique<Object>(std::move(object)));
	else std::get<Object>(itemStack.top().object).AddObject(name, std::move(object));
}

void Json::AddToTop::operator()() {
	if (isArray) {
		Value newVal		= std::move(std::get<ValueArray>(itemStack.top().object));
		std::string newName = std::move(itemStack.top().name);

		itemStack.pop();

		isArray = std::holds_alternative<ValueArray>(itemStack.top().object);

		(*this)(newName, std::move(newVal));
	}
	else {
		Object newObj		= std::move(std::get<Object>(itemStack.top().object));
		std::string newName = std::move(itemStack.top().name);

		itemStack.pop();

		isArray = std::holds_alternative<ValueArray>(itemStack.top().object);

		(*this)(newName, std::move(newObj));
	}
}

Json::Json(const std::string& source) { Parse(source); }

// Because this is assuming a compressed string, this would
// then also assume there are no "decorartive" whitespace
void Json::Parse(const std::string& source) {

	std::string_view sourceView(source);
	std::stack<Item> itemStack;
	// The empty object is the new baseobject
	itemStack.emplace("", Object{});
	// Skipping first char, which is opening '{'
	// Skipping second char too, which is the opening '"'
	sourceView.remove_prefix(1);

	bool isArray{ false };

	// Function for updating top of stack
	AddToTop topFunction(isArray, itemStack);

	while (sourceView.size()) {
		// Needs to be outside
		std::string name;
		// Name parsing skipped if parsing arrays
		if (!isArray) {
			size_t index{};
			// Removing the starting '"'
			sourceView.remove_prefix(1);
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
			// Empty object
			if (sourceView[1] == '}') {
				// Add empty object into top of list
				topFunction(name, Object{});
				sourceView.remove_prefix(2);
			}
			else {
				// create new object
				itemStack.emplace(std::move(name), Object{});
				// Skip the {
				sourceView.remove_prefix(1);
				isArray = false;
				continue;
			}
		}
		// If it is an array
		else if (sourceView[0] == '[') {
			if (sourceView[1] == ']') {
				// Add empty array to top of list
				topFunction(name, ValueArray{});
				sourceView.remove_prefix(2);
			}
			else {
				itemStack.emplace(std::move(name), ValueArray{});
				// Skip the [ 
				sourceView.remove_prefix(1);
				isArray = true;
				continue;
			}
		}
		// Just a normal value
		else {
			topFunction(name, parseValue(sourceView));
		}

		// If its a ',', that means its just new object afterwards.
		if (sourceView[0] == ',') {
			// Remove ,
			sourceView.remove_prefix(1);
			continue;
		}

		do {
			// If it's a } or ], end of object/array, call the
			// functor to auto pop top and insert it into the next
			// top.
			if (sourceView[0] == '}' || sourceView[0] == ']') {
				// Remove the }/]
				sourceView.remove_prefix(1);

				if (itemStack.size() > 1) topFunction();
				else break; // Last char, it is the root object.
			}
			else {
				// ...??
			}


			// few cases:
			// 1: end of obj/array in list, so },"name"
			// 2: nested obj/array, so }]]} etc.
			if (sourceView[0] == ',') {
				sourceView.remove_prefix(1);
				break;
			}
		} while (true);

	}

	// Itemstack should only have one obj and thats the base obj

	baseObject = std::move(std::get<Object>(itemStack.top().object));
}