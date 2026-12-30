// Copyright (C) Stichting Deltares. All rights reserved.
//
// This file is part of the Probabilistic Library.
//
// The Probabilistic Library is free software: you can redistribute it and/or modify
// it under the terms of the GNU Lesser General Public License as published by
// the Free Software Foundation, either version 3 of the License, or
// (at your option) any later version.
//
// This program is distributed in the hope that it will be useful,
// but WITHOUT ANY WARRANTY; without even the implied warranty of
// MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
// GNU Lesser General Public License for more details.
//
// You should have received a copy of the GNU Lesser General Public License
// along with this program. If not, see <http://www.gnu.org/licenses/>.
//
// All names, logos, and references to "Deltares" are registered trademarks of
// Stichting Deltares and remain full property of Stichting Deltares at all times.
// All rights reserved.
//
#pragma once

#include "BaseHandler.h"
#include "ProjectServer.h"
#include "../Utils/ProbabilisticLibraryException.h"

#define _WINSOCKAPI_

#if __has_include(<windows.h>)
#include <windows.h>
#include <ws2tcpip.h>
#include <filesystem>
#endif

namespace Deltares::Server
{
    class ExternalServerHandler : public BaseHandler
    {
    public:
        ExternalServerHandler(std::string serverName)
        {
            this->serverName = serverName;
        }

        ~ExternalServerHandler()
        {
#if __has_include(<windows.h>)
            if (server_started)
            {
                try
                {
                    // uncaught exceptions not allowed, therefore in try catch block
                    Send("exit");
                    server_started = false;
                    freeaddrinfo(address);
                }
                catch (const std::exception& e)
                {
                    // print exception but ignore further
                    printf("Exit failed: %s", e.what()); 
                }
            }
#endif
        }

#if __has_include(<windows.h>)
        bool CanHandle(const std::string& objectType) override;
        int GetNewId() override;
        int Create(const std::string& objectType) override;
        void Destroy(int id) override;
        void Exit() override;
        double GetValue(int id, const std::string& property) override;
        void SetValue(int id, const std::string& property, double value) override;
        double GetArgValue(int id, const std::string& property, double argument) override;
        bool GetBoolValue(int id, const std::string& property) override;
        void SetBoolValue(int id, const std::string& property, bool value) override;
        int GetIntValue(int id, const std::string& property) override;
        void SetIntValue(int id, const std::string& property, int value) override;
        std::string GetStringValue(int id, const std::string& property) override;
        void SetStringValue(int id, const std::string& property, const std::string& value) override;
        double GetIndexedValue(int id, const std::string& property_, int index) override;
        int GetIndexedIntValue(int id, const std::string& property_, int index) override;
        std::string GetIndexedStringValue(int id, const std::string& property, int index) override;
        void GetArrayValue(int id, const std::string& property, double* values, int size) override;
        void SetArrayValue(int id, const std::string& property, double* values, int size) override;
        void SetArrayIntValue(int id, const std::string& property_, int* values, int size) override;
        void GetArrayIntValue(int id, const std::string& property, int* values, int size) override;
        void GetArrayIdValue(int id, const std::string& property, int* values, int size) override;
        void GetArgValues(int id, const std::string& property, double* values, int size, double* outputValues) override;
        int GetIdValue(int id, const std::string& property_) override;
        int GetIndexedIdValue(int id, const std::string& property_, int index) override;
        double GetIndexedIndexedValue(int id, const std::string& property, int index1, int index2) override;
        void SetIndexedIndexedValue(int id, const std::string& property, int index1, int index2, double value) override;
        void SetIndexedIndexedIntValue(int id, const std::string& property, int index1, int index2, int value) override;
        void Execute(int id, const std::string& method_) override;
#endif

    private:
        std::string serverName;
        bool server_started = false;

#if __has_include(<windows.h>)
        WSADATA wsaData;

        void StartServer();
        std::string Send(std::string message) const;
        SOCKET ConnectSocket() const;
        bool CheckConnection() const;
        void SetParentProcess() const;

        static std::string StringJoin(const std::vector<std::string>& strings, const std::string& delim);
        static std::vector<std::string> StringSplit(std::string& text, const std::string& delimiter);

        void StartProcess(std::string processName, bool waitForExit);
        void UpdateAddressInfo();
        static bool IsServerRunning(std::string processName);
        static DWORD GetPidByName(const std::wstring& processName);

        addrinfo* address = nullptr;
        addrinfo hints;
#endif
    };
}

