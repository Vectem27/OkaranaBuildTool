#pragma once

#include <stdexcept>

namespace OBT
{
    class CoreException : public std::runtime_error
    {
    public: 
        CoreException(const std::string& message) : std::runtime_error(message) {}
    };

    class BadFileException : public CoreException
    {
    public:
        BadFileException(const std::string& message) : CoreException(message) {}
    };

    class InvalidArgumentException : public CoreException
    {
    public:
        InvalidArgumentException(const std::string& message) : CoreException(message) {}
    };

    class OutOfBoundException : public CoreException
    {
    public:
        OutOfBoundException(const std::string& message) : CoreException(message) {}
    };

}