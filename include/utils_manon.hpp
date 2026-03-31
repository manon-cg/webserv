#ifndef UTILS_M_HPP
# define UTILS_M_HPP

#include <string>
#include <vector>
// #include <string_view>
// #include <iostream>

// /** From Douwe's scalar converter. Trims whitespaces from front and back of a string.*/
// void trimSpaceDouwe(std::string inputStr)
// {

// 	while (inputStr.empty() == false && \
// std::isspace(static_cast<unsigned char>(inputStr.front())))
// 	{
// 		inputStr.remove_prefix(1);
// 	}
// 	while (inputStr.empty() == false && \
// std::isspace(static_cast<unsigned char>(inputStr.back())))
// 	{
// 		inputStr.remove_suffix(1);
// 	}
// }

void	trimSpace(std::string &inputStr);

# endif /* UTILS_M_HPP */