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
	using ValueArray = std::vector<Value>;		// maybe should wrap this too...
	using ValueBase = std::variant<bool, int, unsigned, float, double, std::string, ObjectPtr, ValueArray>;

	// Inherits constructor and assignment operator
	class Value : public ValueBase {
	public:
		using ValueBase::ValueBase;
		using ValueBase::operator=;

		// Move only.
		Value(const Value&) = delete;
		Value(Value&&) = default;
		Value& operator=(const Value&) = delete;
		Value& operator=(Value&&) = default;

		template<typename T>
		T* GetType() { return std::get_if<T>(this); }
	};

    class Object {
    private:
		std::unordered_map<std::string, Value> storage;
		friend class Json;
	public:
		Value* GetValue(const std::string& key);
		Object* GetObject(const std::string& key);

		// Overrides old value if key : val already exists
		// Please use addObject if you are adding a full object.
		void AddValue(const std::string& key, Value&& val);
		// Overrides old object if key : val already exists
		void AddObject(const std::string& key, Object&& obj);

		// Removes an item (key : value pair) based on the key
		void RemoveItem(const std::string& key);
    };

private:

	Object baseObject;	// the root

public:

	Json() = default;
	// Use a compressed string
	Json(const std::string& source);
	
	// Move only.
	Json(const Json&) = delete;
	Json(Json&&) = default;
	Json& operator=(const Json&) = delete;
	Json& operator=(Json&&) = default;

	// Parse a new file. Completely wipes old stuff away.
	// If unsure of format, run compress on the string first
	void Parse(const std::string& source);

    // Returns the source string. (Compressed format)
    std::string Source();

	static std::string Prettify(const std::string& source);
	static std::string Compress(const std::string& source);

	// Will never be null, but returning a pointer for consistency's sake
	Object* getRoot();	

private:

	// Parses the value. Does not touch the ending , } or ]
	Value parseValue(std::string_view& sourceView);

	struct Item {
		std::string name;
		std::variant<Object, ValueArray> object;
	};

	// Helper functor to add objects to the top
	// of the itemstack
	// Should I class this..?
	struct AddToTop {
		bool& isArray;
		std::stack<Item>& itemStack;

		AddToTop() = delete;
		AddToTop(bool& isArray, std::stack<Item>& itemStack) : isArray{ isArray }, itemStack{ itemStack } {}

		// If supplied with a value/object, it does not pop the top.
		// It solely adds the supplied value/object into the current top
		// in itemstack, and does not change isArray.
		void operator()(const std::string& name, Value&& value);
		void operator()(const std::string& name, Object&& object);
		// Automatically pops the top of the stack and adds it to the
		// item below, updating isArray alongside
		void operator()();

	};

};