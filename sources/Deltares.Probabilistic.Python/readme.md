[![Python 3.11](https://img.shields.io/badge/Python-3.11-blue.svg)](https://www.python.org/downloads/release/python-31110/) 
[![C++][c++-image]][c++standard]
[![docs2](https://github.com/Deltares/ProbabilisticLibrary/actions/workflows/docs.yml/badge.svg)](https://github.com/Deltares/ProbabilisticLibrary/actions/workflows/docs.yml)

[c++-image]: https://img.shields.io/badge/C++-20-blue.svg?style=flat&logo=c%2B%2B
[c++standard]: https://isocpp.org/std/the-standard

# Probabilistic Library

This is the Probabilistic Library of Deltares.
The library provides a set of routines that enable reliability, uncertainty, and sensitivity analyses.

## Scientific background

The scientific background of the library can be found here:
[scientific_background.pdf](https://github.com/Deltares/ProbabilisticLibrary/releases/download/26.3.1/scientific_background.pdf)

## Python wrapper

A description of the Python classes is given here:
[API documentation](https://deltares.github.io/ProbabilisticLibrary/api_reference/index.html)

### Native proxy reliability

`ProxySettings` and `ProxyReliabilityProject` use the same C++ server handlers as
.NET. Configure a normal reliability project, then wrap it:

```python
from probabilistic_library import (
    DistributionType, ProxyMethodType, ProxyReliabilityProject, ProxySettings,
    ReliabilityMethod, ReliabilityProject,
)


def model(x):
    return 2.0 - x


project = ReliabilityProject()
project.model = model
project.variables['x'].distribution = DistributionType.normal
project.variables['x'].mean = 0.0
project.variables['x'].deviation = 1.0
project.settings.reliability_method = ReliabilityMethod.form

settings = ProxySettings()
settings.method_type = ProxyMethodType.gpr  # or first_order
settings.number_of_runs = 5
proxy = ProxyReliabilityProject(project, settings)
proxy.run()
print(proxy.design_point.reliability_index)
```

Native `run()` supports first-order, second-order, linear-grid and Gaussian-process
training; `number_of_runs` limits total reliability calculations. Results include
`design_points`, `converged` (true-model z tolerance reached or proxy cannot update)
and `total_model_runs`.
Gaussian kernels, noise and the other native settings are exposed by `ProxySettings`.
The wrapper does not implement a separate Python Gaussian optimizer.

For externally trained Python proxies, configure `build_proxy()`,
`check_design_point()`, `process_design_point()`, `can_update_proxy() -> bool`,
`update_proxy()` and `set_uncertainty_offset(offset)`, then call
`run_with_external_proxy()`. The wrapped reliability project's model must evaluate
the external proxy; callbacks own fitting and caller-specific convergence.
Here `number_of_runs` limits updates *after* the initial calculation (zero is valid).
Set `initial_design_point` and `iteration` to resume without rebuilding the initial
proxy. Enable `settings.calculate_uncertainty` and set `uncertainty_band` in
`(0, 0.5]` for mean/low/high runs; `low_design_point` and `high_design_point` expose
the bounds. Offsets are reset and Python callback exceptions propagate to the caller.
As with the existing Python model wrappers, run projects sequentially rather than
concurrently because model callback state is shared.

## Tutorials

See the [Tutorials](https://deltares.github.io/ProbabilisticLibrary/tutorials/tutorials.html) for several demonstrations and instructions on how to use the Probabilistic Library.

The [proxy reliability notebook](../../web/notebooks/proxy_reliability.ipynb) demonstrates
native first-order and Gaussian proxies, Python-managed training, uncertainty bands,
and resuming a calculation.
