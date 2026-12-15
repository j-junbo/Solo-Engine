#include "json.h"

Json::Value* Json::Object::getValue(const std::string& key) {
	if (storage.find(key) == storage.end()) return nullptr;
	return &storage.at(key);
}

Json::Object* Json::Object::getObject(const std::string& key) {
	Value* val = getValue(key);
	if (!val) return nullptr;
	if (ObjectPtr* pointer = val->getType<ObjectPtr>()) {
		if (*pointer) {
			return (*pointer).get();
		}
		else return nullptr;
	}
	else return nullptr;
}

void Json::Object::addValue(const std::string& key, Value&& val) {
	storage[key] = std::move(val);
}

void Json::Object::addObject(const std::string& key, Object&& obj) {
	storage[key] = std::make_unique<Object>(std::move(obj));
}

Json::Json(const std::string& source) { Parse(source); }

void Json::Parse(const std::string& source) {
	
}