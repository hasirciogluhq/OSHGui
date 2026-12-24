#pragma once

#include <iterator>

template<typename Iterator>
struct ReverseRange
{
	Iterator first;
	Iterator last;

	Iterator begin() const { return first; }
	Iterator end() const { return last; }
};

template<typename Range>
auto make_reverse_range(Range &range)
{
	return ReverseRange<decltype(std::rbegin(range))>{ std::rbegin(range), std::rend(range) };
}
