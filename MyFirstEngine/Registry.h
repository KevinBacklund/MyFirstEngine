#pragma once
#include "Entity.h"
#include "SparseSet.h"
#include <unordered_map>
#include <memory>
#include <typeindex>
#include <vector>
#include <utility>
#include <optional>

class Registry {
private:
    Entity next_entity = 0;
    std::vector<Entity> free_entities;
    std::unordered_map<std::type_index, std::unique_ptr<ISparseSet>> component_arrays;

    template <typename T>
    SparseSet<T>& get_component_array() 
    {
        std::type_index type = std::type_index(typeid(T));
        if (component_arrays.find(type) == component_arrays.end()) 
        {
            component_arrays[type] = std::make_unique<SparseSet<T>>();
        }
        return *static_cast<SparseSet<T>*>(component_arrays[type].get());
    }

public:
	Registry() = default;

    Registry(const Registry& other)
        : next_entity(other.next_entity),
        free_entities(other.free_entities)
    {
        for (const auto& [type, sparse_set] : other.component_arrays) 
        {
            component_arrays[type] = sparse_set->clone();
        }
    }

    Registry& operator=(const Registry& other)
    {
        if (this != &other) 
        {
            next_entity = other.next_entity;
            free_entities = other.free_entities;
            component_arrays.clear();
            for (const auto& [type, sparse_set] : other.component_arrays) 
            {
                component_arrays[type] = sparse_set->clone();
            }
        }
        return *this;
    }

    Entity create_entity();
    void destroy_entity(Entity entity);
    void clear();

    template <typename T>
    void add_component(Entity entity, T component)
    {
        get_component_array<T>().insert(entity, std::move(component));
    }

    template <typename T>
    void remove_component(Entity entity)
    {
        get_component_array<T>().remove(entity);
    }

    template <typename T>
    bool has_component(Entity entity) 
    {
        return get_component_array<T>().has(entity);
    }

    template <typename T>
    T& get_component(Entity entity) 
    {
        return get_component_array<T>().get(entity);
    }

    template <typename T>
    std::optional<Entity> find_entity()
    {
        auto& component_array = get_component_array<T>();
        if (!component_array.entities().empty())
        {
            return component_array.entities()[0];
        }
        return std::nullopt;
    }

    template <typename First, typename... Rest, typename Func>
    void for_each(Func&& func)
    {
        auto& firstComponent_array = this->template get_component_array<First>();
        for (Entity entity : firstComponent_array.entities())
        {
            if ((this->template has_component<Rest>(entity) && ...))
            {
                func(
                    entity,
                    firstComponent_array.get(entity),
                    this->template get_component<Rest>(entity)...
                );
            }
        }
    }

};