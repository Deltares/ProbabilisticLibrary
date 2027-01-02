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
using Deltares.Probabilistic.Logging;
using Deltares.Probabilistic.Proxies;
using Deltares.Probabilistic.Proxies2;
using Deltares.Probabilistic.Utils;
using System;

namespace Deltares.Probabilistic.Reliability
{
    public sealed class ProxyRunProject : IDisposable
    {
        private int id;
        private readonly RunProject runProject;
        private readonly ProxySettings proxySettings;
        private ProxyCoefficientSet proxyCoefficients = null;

        public ProxyRunProject(RunProject runProject, ProxySettings proxySettings)
        {
            this.runProject = runProject ?? throw new ArgumentNullException(nameof(runProject));
            this.proxySettings = proxySettings ?? throw new ArgumentNullException(nameof(proxySettings));

            id = Interface.Create("proxy_run_project");
            Interface.SetIntValue(id, "run_project", runProject.ServerId);
            Interface.SetIntValue(id, "proxy_settings", proxySettings.GetId());
        }

        ~ProxyRunProject()
        {
            Dispose();
        }

        public void Dispose()
        {
            if (id != 0)
            {
                Interface.Destroy(id);
                id = 0;
            }

            GC.SuppressFinalize(this);
        }

        public RunProject RunProject => runProject;

        public ProxySettings ProxySettings => proxySettings;

        public ProxyCoefficientSet ProxyCoefficients
        {
            get
            {
                if (proxyCoefficients == null)
                {
                    int coefficientSetId = Interface.GetIdValue(id, "proxy_coefficients");
                    proxyCoefficients = ObjectFactory.GetObject<ProxyCoefficientSet>(coefficientSetId);
                }

                return proxyCoefficients;
            }
            set
            {
                Interface.SetIntValue(id, "proxy_coefficients", value?.GetId() ?? 0);
                proxyCoefficients = value;
            }
        }

        public Evaluation Evaluation => runProject.Realization;

        public bool Converged => Interface.GetBoolValue(id, "converged");

        public int TotalModelRuns => Interface.GetIntValue(id, "total_model_runs");

        public void Run()
        {
            runProject.Realization = null;
            Interface.Execute(id, "run");
            GC.KeepAlive(runProject);
            GC.KeepAlive(proxySettings);
        }

        public void Stop()
        {
            Interface.Execute(id, "stop");
        }
    }
}