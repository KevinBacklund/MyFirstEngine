#pragma once
#include "Entity.h"
#include <vector>
#include <utility>
#include <cassert>
#include <memory> 

class ISparseSet 
{
public:
    virtual ~ISparseSet() = default;
    virtual void remove(Entity entity) = 0;
    virtual bool has(Entity entity) const = 0;
    virtual void clear() = 0;
	virtual std::unique_ptr<ISparseSet> clone() const = 0;
};

template <typename T>
class SparseSet : public ISparseSet 
{
private:
    std::vector<T> dense_data;
    std::vector<Entity> dense_entities;
    std::vector<std::size_t> sparse;

public:
    void insert(Entity entity, T component) 
    {
        if (has(entity)) {
            dense_data[sparse[entity]] = std::move(component);
            return;
        }
        if (entity >= sparse.size()) {
            sparse.resize(entity + 1, NULL_ENTITY);
        }
        sparse[entity] = dense_data.size();
        dense_entities.push_back(entity);
        dense_data.push_back(std::move(component));
    }

    void remove(Entity entity) override
    {
        if (!has(entity)) return;

        std::size_t index_to_remove = sparse[entity];
        std::size_t last_index = dense_data.size() - 1;
        Entity last_entity = dense_entities[last_index];

        dense_data[index_to_remove] = std::move(dense_data[last_index]);
        dense_entities[index_to_remove] = last_entity;
        sparse[last_entity] = index_to_remove;

        dense_data.pop_back();
        dense_entities.pop_back();
        sparse[entity] = NULL_ENTITY;
    }

    void clear() override 
    {
        dense_data.clear();
        dense_entities.clear();
        sparse.clear();
    }

    bool has(Entity entity) const override 
    {
        if (entity >= sparse.size()) return false;
        return sparse[entity] != NULL_ENTITY;
    }

    T& get(Entity entity) 
    {
        assert(has(entity) && "Entity does not have component!");
        return dense_data[sparse[entity]];
    }

	std::unique_ptr<ISparseSet> clone() const override
	{
        return std::make_unique<SparseSet<T>>(*this);
	}

    const auto& entities() const { return dense_entities; }
    auto& data() { return dense_data; }
};
