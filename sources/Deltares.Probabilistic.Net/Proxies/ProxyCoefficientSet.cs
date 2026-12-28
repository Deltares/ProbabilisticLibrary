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
using System.Collections.Generic;
using System.Linq;
using Deltares.Probabilistic.Utils;
using ProxyCoefficient = Deltares.Probabilistic.Proxies2.ProxyCoefficient;

namespace Deltares.Probabilistic.Proxies;

public class ProxyCoefficientSet
{
    private readonly int id;
    private CallBackList<ProxyCoefficient> coefficients;

    public ProxyCoefficientSet()
    {
        id = Interface.Create("proxy_coefficients");
        ObjectFactory.Register(this, id);
    }

    internal ProxyCoefficientSet(int id)
    {
        this.id = id;
        ObjectFactory.Register(this, id);
    }

    ~ProxyCoefficientSet()
    {
        ObjectFactory.Destroy(id);
    }

    internal int GetId() => id;

    public IList<string> Names
    {
        get => Interface.GetArrayStringValue(id, "names");
        set => Interface.SetStringValue(id, "names", value == null ? string.Empty : string.Join(";", value));
    }

    public ProxyCoefficient ZCoefficients
    {
        get
        {
            int coefficientId = Interface.GetIdValue(id, "z_coefficients");
            return coefficientId == 0 ? null : ObjectFactory.GetObject<ProxyCoefficient>(coefficientId);
        }
        set => Interface.SetIntValue(id, "z_coefficients", value?.GetId() ?? 0);
    }

    public IList<ProxyCoefficient> Coefficients
    {
        get
        {
            if (coefficients == null)
            {
                coefficients = new CallBackList<ProxyCoefficient>(CoefficientsChanged);
                foreach (int coefficientId in Interface.GetArrayIdValue(id, "coefficients"))
                {
                    coefficients.AddWithoutCallBack(ObjectFactory.GetObject<ProxyCoefficient>(coefficientId));
                }
            }

            return coefficients;
        }
    }

    private void CoefficientsChanged(ListOperationType operation, ProxyCoefficient item)
    {
        Interface.SetArrayIntValue(id, "coefficients", coefficients.Select(p => p.GetId()).ToArray());
    }
}