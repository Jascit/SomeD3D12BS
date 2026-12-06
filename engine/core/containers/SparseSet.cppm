/* SPDX-License-Identifier: Apache-2.0 */

/**
 * @file    SparseSet.cppm
 * @brief
 *
 * @date    15/11/2026
 *
 * @copyright Copyright (c) 2026 The Project Contributors
 */
module;
#include <cstdint>
#include <diagnostic/assert.hpp>
#include <span>
#include <vector>
export module core.sparse_set;

export namespace core
{
template <typename IndexT = std::uint32_t> class ISparseSetBase
{
  public:
    using index_type = IndexT;

    virtual ~ISparseSetBase() = default;

    [[nodiscard]] virtual bool has(index_type e) const noexcept = 0;
    virtual void remove(index_type e) noexcept = 0;
    [[nodiscard]] virtual std::size_t size() const noexcept = 0;
    [[nodiscard]] virtual bool empty() const noexcept = 0;
    [[nodiscard]] virtual std::span<const index_type> dense() const noexcept = 0;
};

template <typename T, typename IndexT = std::uint32_t> class ISparseSet : public ISparseSetBase<IndexT>
{
  public:
    using index_type = IndexT;
    using value_type = T;

    [[nodiscard]] virtual T &get(index_type e) noexcept = 0;
    [[nodiscard]] virtual const T &get(index_type e) const noexcept = 0;

    [[nodiscard]] virtual T *try_get(index_type e) noexcept = 0;
    [[nodiscard]] virtual const T *try_get(index_type e) const noexcept = 0;

    virtual T &insert(index_type e, const T &value) = 0;
    virtual T &insert(index_type e, T &&value) = 0;

    [[nodiscard]] virtual std::span<T> data() noexcept = 0;
    [[nodiscard]] virtual std::span<const T> data() const noexcept = 0;
};

template <typename T, typename IndexT = std::uint32_t> class SparseSet final : public ISparseSet<T, IndexT>
{
  public:
    using value_type = T;
    using reference = T &;
    using const_reference = const T &;
    using pointer = T *;
    using const_pointer = const T *;
    using index_type = IndexT;

    [[nodiscard]] constexpr bool has(index_type e) const noexcept override
    {
        return find(e) != npos;
    }

    [[nodiscard]] constexpr reference get(index_type e) noexcept override
    {
        ENGINE_ASSERT(has(e), "Entity {} is not in the set", e);
        return data_[sparse_[e]];
    }

    [[nodiscard]] constexpr const_reference get(index_type e) const noexcept override
    {
        ENGINE_ASSERT(has(e), "Entity {} is not in the set", e);
        return data_[sparse_[e]];
    }

    [[nodiscard]] constexpr pointer try_get(index_type e) noexcept override
    {
        const index_type i = find(e);
        return i != npos ? &data_[i] : nullptr;
    }

    [[nodiscard]] constexpr const_pointer try_get(index_type e) const noexcept override
    {
        const index_type i = find(e);
        return i != npos ? &data_[i] : nullptr;
    }

    template <typename... Args> constexpr reference emplace(index_type e, Args &&...args)
    {
        ENGINE_ASSERT(e != npos, "Invalid entity id");
        ENGINE_ASSERT(!has(e), "Entity {} is already in the set", e);

        if (e >= sparse_.size())
        {
            sparse_.resize(static_cast<std::size_t>(e) + 1, npos);
        }

        const auto i = static_cast<index_type>(dense_.size());
        reference value = data_.emplace_back(std::forward<Args>(args)...);
        dense_.push_back(e);
        sparse_[e] = i;
        return value;
    }

    constexpr reference insert(index_type e, const T &value) override
    {
        return emplace(e, value);
    }

    constexpr reference insert(index_type e, T &&value) override
    {
        return emplace(e, std::move(value));
    }

    constexpr void remove(index_type e) noexcept override
    {
        ENGINE_ASSERT(has(e), "Entity {} is not in the set", e);
        const index_type i = sparse_[e];
        const index_type last = dense_.back();

        if (last != e)
        {
            data_[i] = std::move(data_.back());
            dense_[i] = last;
            sparse_[last] = i;
        }
        data_.pop_back();
        dense_.pop_back();
        sparse_[e] = npos;
    }

    [[nodiscard]] constexpr std::size_t size() const noexcept override
    {
        return dense_.size();
    }
    [[nodiscard]] constexpr bool empty() const noexcept override
    {
        return dense_.empty();
    }

    [[nodiscard]] constexpr std::span<T> data() noexcept override
    {
        return {data_.data(), data_.size()};
    }
    [[nodiscard]] constexpr std::span<const T> data() const noexcept override
    {
        return {data_.data(), data_.size()};
    }
    [[nodiscard]] constexpr std::span<const index_type> dense() const noexcept override
    {
        return {dense_.data(), dense_.size()};
    }

  private:
    static constexpr index_type npos = std::numeric_limits<index_type>::max();

    [[nodiscard]] constexpr index_type find(index_type e) const noexcept
    {
        if (e >= sparse_.size())
        {
            return npos;
        }
        const index_type i = sparse_[e];
        return (i < dense_.size() && dense_[i] == e) ? i : npos;
    }

    std::vector<index_type> sparse_;
    std::vector<index_type> dense_;
    std::vector<value_type> data_;
};
} // namespace core