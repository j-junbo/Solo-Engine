#pragma once
#include <variant>
#include <string>
#include <unordered_map>
#include <array>
#include <memory>

class Json {
public:

	// Forward declaration
	struct Value;
	struct Object;
	
	using ObjectPtr = std::unique_ptr<Object>;
	using ValueArray = std::vector<Value>;
	using ValueBase = std::variant<bool, int, unsigned, float, double, std::string, ObjectPtr, ValueArray>;

	// Inherits constructor and assignment operator
	class Value : ValueBase {
	public:
		using ValueBase::ValueBase;
		using ValueBase::operator=;

		// Move only.
		Value(const Value&) = delete;
		Value(Value&&) = default;
		Value& operator=(const Value&) = delete;
		Value& operator=(Value&&) = default;

		template<typename T>
		T* getType() { return std::get_if<T>(this); }
	};

    class Object {
    private:
		std::unordered_map<std::string, Value> storage;
		friend class Json;
	public:
		Value* getValue(const std::string& key);
		Object* getObject(const std::string& key);

		// Overrides old value if key : val already exists
		// Please use addObject if you are adding a full object.
		void addValue(const std::string& key, Value&& val);
		// Overrides old object if key : val already exists
		void addObject(const std::string& key, Object&& obj);
    };

private:

	Object baseObject;	// the root

public:

	Json() = default;
	Json(const std::string& source);
	
	// Move only.
	Json(const Json&) = delete;
	Json(Json&&) = default;
	Json& operator=(const Json&) = delete;
	Json& operator=(Json&&) = default;

	// Parse a new file. Completely wipes old stuff away.
	void Parse(const std::string& source);

    // Returns the source string.
    std::string Source();

	static std::string Prettify(const std::string& source);
	static std::string Compress(const std::string& source);

	// Will never be null, but returning a pointer for consistency's sake
	Object* getRoot();	

};