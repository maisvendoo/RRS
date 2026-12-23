#ifndef     TRACKER_H
#define     TRACKER_H

#include    <array>
#include    <cstddef>

//------------------------------------------------------------------------------
//
//------------------------------------------------------------------------------
template <typename T, std::size_t N = 2>
class Tracker
{
    static_assert(N >= 2, "Tracker size N must be at least 2");

public:
    constexpr Tracker(T inital = T{}) noexcept
    {
        reset(inital);
    }

    /// @brief Обновляет историю трекера если переданный элемент отличный от последнего
    /// @param current новый элемент для истории
    /// @return обновлена была история или нет
    bool pushIfChanged(T current) noexcept
    {
        if (current == history_[0])
        {
            changed_ = false;
            return false;
        }
        
        for (std::size_t i = N - 1; i > 0; --i)
        {
            history_[i] = history_[i - 1];
        }

        history_[0] = current;
        changed_ = true;
        return true;
    }

    /// @brief Получение конкретного элемента из истории
    /// @param steps_back на сколько шагов назад надо сделать, чтобы получить искомый элемент
    /// @return элемент из истории на конкретной позиции
    constexpr T operator[](std::size_t steps_back) const noexcept
    {
        return history_[steps_back < N ? steps_back : N - 1];
    }

    /// @brief
    /// @return текущий элемент из истории
    constexpr T current() const noexcept  { return history_[0]; }
    /// @brief 
    /// @return предыдущий элемет из истории
    constexpr T previous() const noexcept { return history_[1]; }

    /// @brief очистка истории указаным значением
    /// @param value значение которым заполнить историю
    void reset(T value = T{}) noexcept
    {
        history_.fill(value);
    }
    
    /// @brief Позвоялет узнать был ли обновлена история на его текущем шаге(pushIfChanged),
    /// true если был обновлён, false если не был / прошёл новый цикл попытки обновить трекер
    /// @return был ли обновлён список на текущем его обновлении
    bool hasChanged() const noexcept { return changed_; }

private:
    bool changed_ = false;
    std::array<T, N> history_{};
};

#endif // TRACKER_H
