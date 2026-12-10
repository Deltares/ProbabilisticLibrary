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
#include <vector>
#include <functional>

#include "ModelInputParameter.h"
#include "ModelSample.h"
#include "RunSettings.h"
#include "ZValueConverter.h"
#include "SampleRepository.h"

namespace Deltares::Models
{
    using ZLambda = std::function<void(ModelSample&)>;
    using ZMultipleLambda = std::function<void(std::vector<ModelSample*>)>;
    using ZBetaLambda = std::function<double(ModelSample&)>;

    using ZValuesCallBackPtr = void(*)(const double* data, int size, double* outputValues);
    using ZValuesMultipleCallBackPtr = void(*)(int arraySize, double** data, int inputSize, double** outputValues);
    using EmptyCallBackPtr = void(*)();

    using ZValuesCallBack = std::function<void(const double* data, int size, double* outputValues)>;
    using ZValuesMultipleCallBack = std::function<void(int arraySize, double** data, int inputSize, double** outputValues)>;
    using EmptyCallBack = std::function<void()>;

    // C-compatible callback type, retained for the exported API.
    using ProgressCallbackPtr = void (*)(double);
    using DetailedProgressCallbackPtr = void(*)(int step, int loop, double reliability, double convergence);
    using TextualProgressCallbackPtr = void(*)(int progressIndicator, const char* text);

    // Internal C++ callback type.
    using ProgressCallback = std::function<void(double)>;
    using DetailedProgressCallback = std::function<void(int step, int loop, double reliability, double convergence)>;
    using TextualProgressCallback = std::function<void(int progressIndicator, const char* text)>;


    class ZModel
    {
    public:
        ZModel() = default;

        explicit ZModel(const ZLambda& zLambda, const ZMultipleLambda& zMultipleLambda = nullptr) :
            zLambda(zLambda), zMultipleLambda(zMultipleLambda)
        {
            callbackAssigned = zLambda != nullptr;
        }

        ZModel(const ZValuesCallBack& zValuesLambda, const ZValuesMultipleCallBack& zValuesMultipleLambda = nullptr)
        {
            this->zLambda = this->getLambdaFromZValuesCallBack(zValuesLambda);
            this->zMultipleLambda = this->getLambdaFromZValuesMultipleCallBack(zValuesMultipleLambda);

            callbackAssigned = this->zLambda != nullptr;
        }

        void setMultipleCallback(const ZValuesMultipleCallBack& multipleCallBack)
        {
            this->zMultipleLambda = this->getLambdaFromZValuesMultipleCallBack(multipleCallBack);
        }

        void setModelSampleCallback(Models::ModelSampleCallback modelSampleCallBack)
        {
            this->zLambda = modelSampleCallBack ? this->getLambdaFromModelSampleCallBack(modelSampleCallBack) : nullptr;
            this->callbackAssigned = this->zLambda != nullptr;
        }

        void setMultipleModelSampleCallback(Models::MultipleModelSampleCallback modelSampleCallBack)
        {
            this->zMultipleLambda = this->getLambdaFromMultipleModelSampleCallBack(modelSampleCallBack);
        }

        /**
         * \brief Name of the model
         */
        std::string name = "";

        /**
         * \brief Input parameters of the model
         */
        std::vector<std::shared_ptr<ModelInputParameter>> inputParameters;

        /**
         * \brief Output parameters of the model
         */
        std::vector<std::shared_ptr<ModelInputParameter>> outputParameters;

        /**
         * \brief Makes the model ready for invocations
         */
        virtual void initializeForRun();

        void setRunMethod(const EmptyCallBack& runMethod)
        {
            this->runMethod = runMethod;
        }

        void setNextCalculation(const EmptyCallBack& nextCalculation)
        {
            this->nextMethod = nextCalculation;
        }

        /**
         * \brief The index of the underlying model values if the model returns an array or tuple
         */
        int Index = 0;

        /**
         * \brief Calculates the z-value of a sample based on a calculated sample
         */
        std::shared_ptr<ZValueConverter> zValueConverter = std::make_shared<ZValueConverter>();

        /**
         * Sets a method which directly calculates a beta value in a direction, only used by combine functions
         * \param zBetaLambda method calculating beta
         */
        void setBetaLambda(const ZBetaLambda& zBetaLambda)
        {
            this->zBetaLambda = zBetaLambda;
        }

        /**
         * Sets the constraint method for use in optimization routines
         * \param zConstraint constraint method
         */
        void setConstraint(const ZBetaLambda& zConstraint)
        {
            this->zConstraint = zConstraint;
        }

        /**
         * Indicates whether a constraint method has been set
         * @return Indication
         */
        bool hasConstraint() const
        {
            return zConstraint != nullptr;
        }

        /**
         * \brief defines the maximum number of parallel processes or threads
         * \param maxProcesses Maximum number of parallel processes or threads
         */
        void setMaxProcesses(int maxProcesses);

        /**
         * \brief Sets how to handle an invalid result
         * \param handleInvalidType The way of handling
         */
        void setHandleInvalidType(HandleInvalidType handleInvalidType)
        {
            this->handleInvalidType = handleInvalidType;
        }

        /**
         * \brief Calculates a sample
         */
        virtual void invoke(ModelSample& sample);

        /**
         * \brief Calculates a number of samples
         */
        virtual void invoke(const std::vector<ModelSample*>& samples);

        double getBeta(ModelSample& sample) const;

        double getConstraint(ModelSample& sample) const;

        bool canCalculateBeta() const
        {
            return this->zBetaLambda != nullptr;
        }

        int getModelRuns() const
        {
            return modelRuns;
        }

        void resetModelRuns()
        {
            modelRuns = 0;
        }

        void setAllowRepository(bool allowRepository)
        {
            this->isRepositoryAllowed = allowRepository;
        }

        void setUseZFromSample(bool useZFromSample)
        {
            this->useZFromSample = useZFromSample;
        }

        void clearRepository()
        {
            this->repository.clear();
        }

        /**
         * \brief Reports whether these settings have valid values
         * \param report Report in which the validity is reported
         * \param subject String describing the validated object
         */
        virtual void validate(Logging::ValidationReport& report, const std::string& subject) const;

        /**
         * \brief Indicates whether the model has been assigned with a valid callback
         */
        bool callbackAssigned = true;

        /**
         * \brief Informs that the next calculation will be performed
         */
        void next() const
        {
            if (nextMethod != nullptr)
            {
                nextMethod();
            }
        }

    protected:
        int modelRuns = 0;
    private:
        ZLambda zLambda = nullptr;
        ZMultipleLambda zMultipleLambda = nullptr;
        ZBetaLambda zBetaLambda = nullptr;
        ZBetaLambda zConstraint = nullptr;
        EmptyCallBack runMethod = nullptr;
        EmptyCallBack nextMethod = nullptr;
        int maxProcesses = 1;
        int inputParametersCount = 0;
        int outputParametersCount = 0;
        ZLambda getLambdaFromZValuesCallBack(const ZValuesCallBack& zValuesLambda) const;
        ZMultipleLambda getLambdaFromZValuesMultipleCallBack(const ZValuesMultipleCallBack& zValuesMultipleLambda) const;
        HandleInvalidType handleInvalidType = HandleInvalidType::Ignore;

        ZLambda getLambdaFromModelSampleCallBack(ModelSampleCallback modelSampleLambda) const;
        ZMultipleLambda getLambdaFromMultipleModelSampleCallBack(MultipleModelSampleCallback modelSampleLambda) const;

        /**
         * \brief Calculates a sample
         */
        void invokeLambda(ModelSample& sample) const;

        /**
         * \brief Calculates a number of samples
         */
        void invokeMultipleLambda(std::vector<ModelSample*>& samples) const;

        /**
         * \brief Handles the calculation time
         */
        void RegisterCalculationTime(long long elapsedTime, int samples = 1);

        /**
         * \brief Indicates whether calculation time should be measured
         */
        bool measureCalculationTime = true;

        /**
         * \brief Indicates the number of samples from which the calculation time is measured
         */
        int measuredCalculationTimes = 0;

        /**
         * \brief Indicates the maximum number of samples from which the calculation time will be measured
         */
        int maxMeasuredCalculationTimes = 100;

        /**
         * \brief Indicates whether the repository is allowed
         */
        bool isRepositoryAllowed = true;

        /**
         * \brief Indicates whether samples should be saved in repository
         */
        bool useSampleRepository = false;

        /**
         * \brief Indicates whether the z value from the sample should be used
         */
        bool useZFromSample = false;

        /**
         * \brief Holds calculated samples
         */
        SampleRepository repository = SampleRepository();

        /**
         * \brief Handles an invalid sample
         * \param sample The sample which can be invalid
         */
        void handleInvalidSample(ModelSample& sample) const;
    };
}

