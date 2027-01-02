#include <exception>                       
#include <type_traits>
#include <regex>

template <class T>
class Validator{
private:
    const T& value;
    bool converse = false;
    Validator& check(bool matched){
        if(matched == converse) throw std::exception{};
        return *this;
    }
public:
    explicit Validator(const T& value):value(value),And(*this),Or(*this),but(*this){}
    Validator& And; 
    Validator& Or;
    Validator& but;
    Validator& Not(){
        converse = !converse;
        return *this;                 
    }
    Validator& toBe(const T& other){
        return check(value == other);
    }
    
    template <class U>
    Validator& toBe(){
        static_assert(std::is_base_of_v<T,U>, "U must derive from T");
        static_assert(std::is_polymorphic_v<T>, "T must be polymorphic");
        bool matched = (dynamic_cast<const U*>(&value) != nullptr);
        return check(matched);
    }

    template <class First, class... Rest>
    Validator& toBeOneOf(const First& first, const Rest&... rest) {
        bool matched = (value == first) || ((value == rest) ||...);
        if(matched == converse) throw std::exception{};
        return *this;
    }
    
    Validator& le(const T& other){
        return check(value <= other);
    }

    Validator& ge(const T& other){
        return check(value >= other);
    }

    Validator& toBeConsistedOf(const T& allowed){
        for(auto ch: value){
            if(allowed.find(ch) == T::npos) return check(false);
        }
        return check(true);
    }

    Validator& toMatch(const T& pattern) {
        using CharT = typename T::value_type;
        const std::basic_regex<CharT> rule(pattern);
        return check(std::regex_match(value,rule));
    }
};

template <class T>
Validator<T> expect(const T& value){
    return Validator<T>(value);
}