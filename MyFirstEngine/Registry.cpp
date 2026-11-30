#include "Registry.h"

Entity Registry::create_entity() 
{
    if (!free_entities.empty())
    {
        Entity id = free_entities.back();
        free_entities.pop_back();
        return id;
    }
    return next_entity++;
}

void Registry::destroy_entity(Entity entity) 
{
    for (auto& [type, component_array] : component_arrays) {
        component_array->remove(entity);
    }
    free_entities.push_back(entity);
}

void Registry::clear() 
{
    for (auto& [type, array] : component_arrays)
    {
        array->clear();
    }
    free_entities.clear();
    next_entity = 0;
}