/* SPDX-License-Identifier: Apache-2.0 */

/**
 * @file    EntityManager.cppm
 * @brief
 *
 * @date    15/11/2026
 *
 * @copyright Copyright (c) 2026 The Project Contributors
 */
module;
#include <cstdint>
export module ecs.entity_manager;
import core.sparse_set;

export namespace ecs
{
template <typename T> class EntityTraits
{
    using entity_type = T;
    using value_type = T::value_type;
    constexpr value_type mask = calculate_entity_mask<value_type>();
    constexpr value_type offset = calculate_entity_offset<value_type>();

  public:
    [[nodiscard]] static value_type id(const entity_type &entity) noexcept
    {
        return entity.id & mask;
    }

    [[nodiscard]] static value_type version(const entity_type &entity) noexcept
    {
        return entity.id >> offset;
    }

    [[nodiscard]] static entity_type make_entity(value_type id, value_type version) noexcept
    {
        entity_type entity{.id = (id & mask) | (version << offset)};
        return entity;
    }
};

class EntityManager
{
public:
    
private:
    core::SparseSet<core::ISparseSetBase<core::entity_type>> compoents_;
};
} // namespace ecs