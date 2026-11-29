#pragma once
#include "Entity.h"
#include "SparseSet.h"
#include <unordered_map>
#include <memory>
#include <typeindex>
#include <vector>
#include <utility>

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
    Entity create_entity();
    void destroy_entity(Entity entity);

    template <typename T>
    void add_component(Entity entity, T component)
    {
        get_pool<T>().insert(entity, std::move(component));
    }

    template <typename T>
    void remove_component(Entity entity)
    {
        get_pool<T>().remove(entity);
    }

    template <typename T>
    bool has_component(Entity entity) 
    {
        return get_pool<T>().has(entity);
    }

    template <typename T>
    T& get_component(Entity entity) 
    {
        return get_pool<T>().get(entity);
    }

    template <typename First, typename... Rest, typename Func>
    void for_each(Func&& func)
    {
        auto& first_pool = get_pool<First>();
        for (Entity entity : first_pool.entities()) 
        {
            if ((has_component<Rest>(entity) && ...)) {
                func(entity, first_pool.get(entity), get_component<Rest>(entity)...);
            }
        }
    }
};