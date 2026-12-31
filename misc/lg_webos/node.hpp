#pragma once

#include <concepts>
#include <cstdint>
#include <initializer_list>
#include <map>
#include <stdexcept>
#include <string>
#include <utility>
#include <variant>
#include <vector>

#include <mpv/client.h>

extern "C" {
#include "misc/node.h"
#include "ta/ta_talloc.h"
}

class Node {
    using Object = std::map<std::string, Node>;
    using Array = std::vector<Node>;
    std::variant<std::nullptr_t, bool, int64_t, double, std::string,
                 Object, Array> data = nullptr;

public:
    Node() = default;
    Node(std::nullptr_t) {}
    Node(double v) : data(v) {}
    Node(const char *v)
    {
        if (v)
            data = std::string(v);
    }
    Node(std::string v) : data(std::move(v)) {}
    Node(std::initializer_list<Object::value_type> items)
        : data(Object(items)) {}

    template<std::integral T>
    Node(T v)
    {
        if constexpr (std::same_as<T, bool>)
            data = v;
        else
            data = checked_int<int64_t>(v);
    }

    static Node object() { return Node({}); }

    static Node array(std::initializer_list<Node> items = {})
    {
        Node result;
        result.data = Array(items);
        return result;
    }

    explicit Node(const mpv_node *src) : Node(src ? *src : mpv_node{}) {}

    explicit Node(const mpv_node &src)
    {
        switch (src.format) {
        case MPV_FORMAT_NONE: break;
        case MPV_FORMAT_FLAG: data = static_cast<bool>(src.u.flag); break;
        case MPV_FORMAT_INT64: data = src.u.int64; break;
        case MPV_FORMAT_DOUBLE: data = src.u.double_; break;
        case MPV_FORMAT_STRING: data = std::string(src.u.string); break;
        case MPV_FORMAT_NODE_MAP: {
            auto &obj = data.emplace<Object>();
            for (int i = 0; i < src.u.list->num; ++i)
                obj.emplace(src.u.list->keys[i], src.u.list->values[i]);
            break;
        }
        case MPV_FORMAT_NODE_ARRAY: {
            auto &arr = data.emplace<Array>();
            for (int i = 0; i < src.u.list->num; ++i)
                arr.emplace_back(src.u.list->values[i]);
            break;
        }
        default:
            throw std::invalid_argument("Unsupported mpv node format");
        }
    }

    bool is_null() const
    {
        return std::holds_alternative<std::nullptr_t>(data);
    }
    bool is_object() const { return std::holds_alternative<Object>(data); }
    bool is_array() const { return std::holds_alternative<Array>(data); }
    bool is_string() const { return std::holds_alternative<std::string>(data); }
    bool is_number_integer() const { return std::holds_alternative<int64_t>(data); }

    size_t size() const
    {
        if (is_object())
            return std::get<Object>(data).size();
        if (is_array())
            return std::get<Array>(data).size();
        return is_null() ? 0 : 1;
    }

    bool contains(const std::string &key) const
    {
        return is_object() && std::get<Object>(data).contains(key);
    }

    Node &operator[](const std::string &key)
    {
        if (is_null())
            data.emplace<Object>();
        return std::get<Object>(data)[key];
    }

    const Node &operator[](const std::string &key) const
    {
        return std::get<Object>(data).at(key);
    }

    Node &operator[](size_t i) { return std::get<Array>(data).at(i); }
    const Node &operator[](size_t i) const
    {
        return std::get<Array>(data).at(i);
    }

    void push_back(Node item)
    {
        if (is_null())
            data.emplace<Array>();
        std::get<Array>(data).push_back(std::move(item));
    }

    template<class T>
    T get() const
    {
        if constexpr (std::integral<T> && !std::same_as<T, bool>)
            return checked_int<T>(std::get<int64_t>(data));
        else if constexpr (std::floating_point<T>)
            return static_cast<T>(std::get<double>(data));
        else
            return std::get<T>(data);
    }

    template<class T>
    T value(const std::string &key, T fallback) const
    {
        return contains(key) ? (*this)[key].get<T>() : fallback;
    }

    std::string value(const std::string &key, const char *fallback) const
    {
        return value<std::string>(key, fallback);
    }

    [[nodiscard]] mpv_node *to_mpv(void *parent = nullptr) const
    {
        auto *result = talloc_zero(parent, mpv_node);
        write(*result, result);
        return result;
    }

private:
    template<class T, class U>
    static T checked_int(U v)
    {
        if (!std::in_range<T>(v))
            throw std::out_of_range("mpv node integer out of range");
        return static_cast<T>(v);
    }

    void write(mpv_node &dst, void *parent) const
    {
        if (auto flag = std::get_if<bool>(&data)) {
            dst.format = MPV_FORMAT_FLAG;
            dst.u.flag = *flag;
        } else if (auto integer = std::get_if<int64_t>(&data)) {
            dst.format = MPV_FORMAT_INT64;
            dst.u.int64 = *integer;
        } else if (auto number = std::get_if<double>(&data)) {
            dst.format = MPV_FORMAT_DOUBLE;
            dst.u.double_ = *number;
        } else if (auto str = std::get_if<std::string>(&data)) {
            dst.format = MPV_FORMAT_STRING;
            dst.u.string = talloc_strdup(parent, str->c_str());
        } else if (auto obj = std::get_if<Object>(&data)) {
            dst.format = MPV_FORMAT_NODE_MAP;
            dst.u.list = talloc_zero(parent, mpv_node_list);
            for (const auto &[key, item] : *obj) {
                auto *child = node_map_add(&dst, key.c_str(), MPV_FORMAT_NONE);
                item.write(*child, dst.u.list);
            }
        } else if (auto arr = std::get_if<Array>(&data)) {
            dst.format = MPV_FORMAT_NODE_ARRAY;
            dst.u.list = talloc_zero(parent, mpv_node_list);
            for (const auto &item : *arr)
                item.write(*node_array_add(&dst, MPV_FORMAT_NONE), dst.u.list);
        }
    }
};
