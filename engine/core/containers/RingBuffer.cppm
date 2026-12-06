/* SPDX-License-Identifier: Apache-2.0 */

/**
 * @file    RingBuffer.cppm
 * @brief
 *
 * @date    22/11/2026
 *
 * @copyright Copyright (c) 2026 The Project Contributors
 */
module;
#include <cstddef>
#include <memory>
#include <type_traits>
export module core.ring_buffer;
// TODO: гард похано охороняє коли копіюються 2 різні адреси
// TODO: розібратися з ноексептами в копі
// TODO: доробити рінгбаффер
export namespace core
{
template <typename It, typename Allocator> class CloneHelper
{
    using value_type = std::iterator_traits<It>::value_type;

  public:
    ~Fucker() noexcept(std::is_nothrow_destructible_v<value_type>)
    {
        for (; first_ != current_; ++first_)
        {
            std::allocator_traits<Allocator>::destroy(allocator_.get(), first_);
        }
    }

    Fucker(It start, Allocator &allocator) noexcept : first_(start), current_(start), allocator_(allocator)
    {
    }

    template <typename... Args>
    void construct_one(Args &&...args) noexcept(std::is_nothrow_constructible_v<value_type, Args...>)
    {
        std::allocator_traits<Allocator>::construct(allocator_.get(), current_, std::forward<Args>(args)...);
        current_++;
    }

    [[nodiscard]] It release_and_get() noexcept
    {
        first_ = current_;
        return current_;
    }

  private:
    It first_;
    It current_;
    std::reference_wrapper<Allocator> allocator_;
};

template <typename It, typename Allocator>
It copy_uninitialized(It first, It last, It dst, Allocator &allocator) noexcept
{
    using value_type = std::iterator_traits<It>::value_type;
    auto first_raw = std::to_address(first);
    auto last_raw = std::to_address(last);
    auto dst_raw = std::to_address(dst);
    ptrdiff_t count = last_raw - first_raw;
    if constexpr (std::is_trivially_copyable_v<value_type>)
    {
        memcpy(dst_raw, first_raw, sizeof(value_type) * count);
    }
    else
    {
        Fucker fuck(dst, allocator);
        for (auto it = first_raw; it < last_raw; ++it)
        {
            fuck.construct_one(*it);
        }
        return fuck.get_and_release();
    }
}

template <typename T, typename Allocator> class RingBuffer
{
  public:
    using value_type = T;
    using reference = T &;
    using const_reference = const T &;
    using pointer = T *;
    using const_pointer = const T *;
    using allocator_type = Allocator;
    using size_type = std::size_t;
    using ptrdiff = std::ptrdiff_t;

    ~RingBuffer() noexcept
    {
        destroy_range(first_, last_);
        allocator_.deallocate(start_, start_ - end_);
    }

    RingBuffer(RingBuffer &&other) noexcept
        : allocator_(std::move(other.allocator_)), start_(std::exchange(other.start_, nullptr)),
          end_(std::exchange(other.end_, nullptr)), first_(std::exchange(other.first_, 0)),
          last_(std::exchange(other.last_, 0))
    {
    }

    RingBuffer(const RingBuffer &other)
        : allocator_(std::allocator_traits<allocator_type>::select_on_container_copy_construction(other.allocator_)),
          start_(nullptr), end_(nullptr), first_(0), last_(0)
    {
    }

    auto operator=(const RingBuffer &other) noexcept -> RingBuffer &
    {
    }

    auto operator=(RingBuffer &&other) noexcept -> RingBuffer &
    {
    }

    void copy_from(const RingBuffer& other) noexcept
    {
        pointer other_start = other.start_;
        pointer other_end = other.end_;
        size_type other_first = other.first_;

        size_type to_copy = other.size();

        if (to_copy == 0)
        {
            return;
        }

        ptrdiff f = std::min(to_copy, other_end - (other_start + other_first));
        // allocate -> copy
        pointer dst = allocator_.allocate(to_copy);
        pointer source = other_start + other_first;
        if constexpr (std::is_trivially_copyable_v<value_type>)
        {
            memcpy(dst, source, sizeof(value_type) * f);
        }
        else
        {
            for (size_type i = 0; i < f; i++)
            {
                std::allocator_traits<allocator_type>::construct(allocator_, dst + i, *(source + i));
            }
        }
        size_type diff = to_copy - f;
        if (diff != 0)
        {
            // copy from beginning diff countof elems
            source = other_start;
            dst = dst + f;
            if constexpr (std::is_trivially_copyable_v<value_type>)
            {
                memcpy(dst, source, sizeof(value_type) * diff);
            }
            else
            {
                for (size_type i = 0; i < diff; i++)
                {
                    std::allocator_traits<allocator_type>::construct(allocator_, dst + i, *(source + i));
                }
            }
        }
    }

    RingBuffer(size_type n, const allocator_type &allocator = allocator_type())
    {
    }

    RingBuffer(const allocator_type &allocator = allocator_type()) noexcept
    {
    }

    [[nodiscard]] value_type pop() noexcept
    {
    }

    template <typename... Args> T &emplace(Args &&args) noexcept(std::is_nothrow_constructible_v<value_type, Args...>)
    {
    }

    void insert(const value_type &element) noexcept(std::is_nothrow_copy_constructible_v<value_type>)
    {
    }

    void insert(value_type &&element) noexcept(std::is_nothrow_move_constructible_v<value_type>)
    {
    }

    [[nodiscard]] size_type size() noexcept
    {
    }

    [[nodiscard]] bool empty() noexcept
    {
    }

    void resize(size_type size)
    {
    }

    void reserve(size_type capacity)
    {
    }

  private:
    void destroy_range(pointer first, pointer last) noexcept(std::is_nothrow_destructible_v<value_type>)
    {
    }

    pointer start_;
    pointer end_;
    size_type first_;
    size_type last_;
    [[maybe_unused]] allocator_type allocator_;
};
} // namespace core