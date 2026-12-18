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
#include <gtest/gtest.h>
#include "Reliability/TestStartPointCalculator.h"
#include "Reliability/TestReliabilityMethods.h"
#include "Reliability/TestLatinHyperCube.h"
#include "Reliability/TestNumIntShared.h"
#include "Math/TestCholeskiDecomposition.h"
#include "Math/TestNumericSupport.h"
#include "Math/TestKMean.h"
#include "Math/TestMatrixInverse.h"
#include "Math/TestMatrixMultiplication.h"
#include "Math/TestRandom.h"
#include "Math/TestShuffleItems.h"
#include "Math/TestVector1D.h"
#include "Math/TestRootfinder.h"
#include "Math/TestSpecialFunctions.h"
#include "Combin/HohenbichlerTests.h"
#include "Combin/IntEqualElementsTests.h"
#include "Combin/UpscaleTests.h"
#include "Combin/CombinElementsTests.h"
#include "Combin/CombinerTests.h"
#include "Combin/ComputeBetaSectionTests.h"
#include "Statistics/TestStandardNormal.h"
#include "Statistics/TestCopula.h"
#include "Distributions/TestDistributions.h"
#include "Statistics/TestXfromU.h"
#include "Statistics/TestStochast.h"
#include "Math/TestMatrix.h"
#include "Math/TestStatisticsCalculator.h"
#include "Model/TestRunModel.h"
#include "Uncertainty/TestUncertainty.h"
#include "Sensitivity/TestSensitivity.h"
#include "Optimization/TestCobyla.h"
#include "Optimization/TestGridSearch.h"
#include "Optimization/TestAdaptiveParticleSwarmOptimization.h"
#include "Proxies/TestProxies.h"
#include "Utils/TestExceptions.h"
#include "Utils/TestString.h"
#include "Reliability/Waarts/TestWaartsLinearResistance.h"
#include "Reliability/Waarts/TestWaartsNoisyLimitState.h"
#include "Reliability/Waarts/TestWaartsResistanceOneQuadraticTerm.h"
#include "Reliability/Waarts/TestWaartsResistanceTenQuadraticTerms.h"
#include "Reliability/Waarts/TestWaartsResistance25QuadraticTerms.h"
#include "Reliability/Waarts/TestWaartsConvexFailureDomain.h"
#include "Reliability/Waarts/TestWaartsOblateSpheroid.h"
#include "Reliability/Waarts/TestWaartsSaddleSurface.h"
#include "Reliability/Waarts/TestWaartsDiscontinuousLimitState.h"
#include "Reliability/Waarts/TestWaartsTwoBranches.h"
#include "Reliability/Waarts/TestWaartsConcaveFailureDomain.h"
#include "Reliability/Waarts/TestWaartsSeriesSystem.h"
#include "Reliability/Waarts/TestWaartsParallelSystem.h"
#include "Reliability/Waarts/TestWaartsResistance25QuadraticTermsSparse.h"
#include "Server/UnitTestProjectHandler.h"
#include "Server/IntegrationTestProjectHandler.h"

using namespace Deltares::Probabilistic::Test;
using namespace Deltares::Optimization::Test;

int main(int argc, char** argv)
{
    testing::InitGoogleTest(&argc, argv);
    //::testing::GTEST_FLAG(filter) = "ReliabilityMethodTest.testClustersAdpImpSampling";
    return RUN_ALL_TESTS();
}

TEST(UnitTests, testCombiner)
{
    auto h = CombinerTest();
    h.allCombinerTests();
}

TEST(UnitTests, testCombinTwoElements)
{
    auto h = CombinElementsTests();
    h.runAllCombineTwoElementsTests();
}

TEST(UnitTests, testCombinMultipleElements)
{
    auto h = CombinElementsTests();
    h.runAllCombineMultipleElementsTests();
}

TEST(UnitTests, testLengthEffect)
{
    auto h = CombinElementsTests();
    h.runAllLengthEffectTests();
}

TEST(UnitTests, testComputeBetaSectionTest1)
{
    ComputeBetaSectionTests::Test1();
}

TEST(UnitTests, testComputeBetaSectionTest2)
{
    ComputeBetaSectionTests::Test2();
}

TEST(UnitTests, testComputeBetaSectionTest3)
{
    ComputeBetaSectionTests::Test3();
}

TEST(UnitTests, AllUpscaleInTimeTests)
{
    auto h = UpscaleTests();
    h.runAllUpscaleInTimeTests();
}

TEST(UnitTests, AllEquivalentAlphaTests)
{
    auto h = UpscaleTests();
    h.runAllEquivalentAlphaTests();
}

TEST(UnitTests, AllUpscaleToLargestBlockTests)
{
    auto h = UpscaleTests();
    h.runAllUpscaleToLargestBlockTests();
}

TEST(UnitTests, testIntEqualElements)
{
    auto h = IntEqualElementsTests();
    h.allIntegrateEqualElementsTests();
}

TEST(UnitTests, testHohenbichler)
{
    auto h = HohenbichlerTest();
    h.allHohenbichlerTests();
}

TEST(UnitTests, testCholeskiDecomp)
{
    auto tstCholeskiDecomp = TestCholeskiDecomposition();
    tstCholeskiDecomp.allCholeskyDecompositionTests();
}

TEST(UnitTests, testMatinv)
{
    TestMatrixInverse::all_matinv_tests();
}

TEST(UnitTests, testMatmul)
{
    auto tstMatMul = TestMatrixMultiplication();
    tstMatMul.all_matmul_tests();
}

TEST(MatrixTest, qr_decomposition)
{
    TestMatrix::qr_decomposition();
}

TEST(MatrixTest, linear_equations)
{
    TestMatrix::linear_equations();
}

TEST(MatrixTest, linear_equations_overdetermined)
{
    TestMatrix::linear_equations_overdetermined();
}

TEST(MatrixTest, multiply_with_double)
{
    TestMatrix::multiply();
}

TEST(MatrixTest, add_two_matrices)
{
    TestMatrix::add();
}

TEST(MatrixTest, stream_operator_test)
{
    TestMatrix::matrixStreamOperatorTest();
}

TEST(ProxiesTest, linear_model)
{
    auto testProxies = TestProxies();
    testProxies.testLinearModel();
}

TEST(ProxiesTest, linear_output_only_model)
{
    auto testProxies = TestProxies();
    testProxies.testLinearOutputOnlyModel();
}

TEST(UnitTests, testNumericalSupportLinearInterpolation)
{
    TestNumericSupport::testLinearInterpolate();
}

TEST(UnitTests, testNumericalSupportLogLinearInterpolation)
{
    TestNumericSupport::testLogLinearInterpolate();
}

TEST(UnitTests, testNumericalSupportHarmonicInterpolation)
{
    TestNumericSupport::testHarmonicInterpolate();
}

TEST(UnitTests, testNumericalSupportMinMax)
{
    TestNumericSupport::testMinMaxFunctions();
}

TEST(UnitTests, testNumericalSupportFraction)
{
    TestNumericSupport::testGetFraction();
}

TEST(UnitTests, testNumericalSupportLimit)
{
    TestNumericSupport::testLimit();
}

TEST(UnitTests, testNumericalSupportAreEqual)
{
    TestNumericSupport::testAreEqual();
}

TEST(UnitTests, testKMeanClustering)
{
    auto h = TestKMean();
    h.allKMeanTests();
}

TEST(UnitTests, testStartPointCalculator)
{
    auto tstStartPoint = TestStartPointCalculator();
    tstStartPoint.allStartPointTests();
}

TEST(UnitTests, testNumIntSharedDefaults)
{
    TestNumIntShared::testDefaults();
}

TEST(UnitTests, testNumIntSharedGivenURange1)
{
    TestNumIntShared::testGivenURange();
}

TEST(UnitTests, testNumIntSharedGivenURange2)
{
    TestNumIntShared::testGivenURange2();
}

TEST(UnitTests, testExceptions)
{
    TestExceptions::testProblibExceptions();
}

TEST(UnitTests, testDouble2String)
{
    TestString::testDouble2Str();
}

TEST(UnitTests, testDoubles2String)
{
    TestString::testDoubles2Str();
}

TEST(ReliabilityMethodTest, TestFORM)
{
    TestReliabilityMethods::testFORM();
}

TEST(ReliabilityMethodTest, TestFORMStartMethod)
{
    TestReliabilityMethods::testFORMStartMethod();
}

TEST(ReliabilityMethodTest, TestFORMProgress)
{
    TestReliabilityMethods::testFORMProgress();
}

TEST(ReliabilityMethodTest, TestFORMArray)
{
    TestReliabilityMethods::testFORMArray();
}

TEST(ReliabilityMethodTest, TestFORMVaryingArray)
{
    TestReliabilityMethods::testFORMVaryingArray();
}

TEST(ReliabilityMethodTest, TestValidation)
{
    TestReliabilityMethods::testValidation();
}

TEST(ReliabilityMethodTest, TestLatinHyperCube)
{
    TestLatinHyperCube::testDifferentChunkSizes();
}

TEST(ReliabilityMethodTest, TestLatinHyperCubeBoundedProbability)
{
    TestLatinHyperCube::testBoundedProbability();
}

TEST(ReliabilityMethodTest, TestLatinHyperCubeFailedEvaluations)
{
    TestLatinHyperCube::testFailedEvaluations();
}

TEST(ReliabilityMethodTest, TestLatinHyperCubeModelReturnTypes)
{
    TestLatinHyperCube::testModelReturnTypes();
}

TEST(ReliabilityMethodTest, TestCobylaReliability)
{
    TestReliabilityMethods::testCobylaReliability();
}

TEST(ReliabilityMethodTest, TestNumBisection1)
{
    TestReliabilityMethods::testNumericalBisection();
}

TEST(ReliabilityMethodTest, TestNumBisection2)
{
    TestReliabilityMethods::testNumericalBisectionLinear();
}

TEST(ReliabilityMethodTest, TestNumIntZValueProbability)
{
    TestReliabilityMethods::testNumIntZValueProbability();
}

TEST(ReliabilityMethodTest, TestNumIntProbabilityInverse)
{
    TestReliabilityMethods::testNumericalBisectionLinear();
}

TEST(ReliabilityMethodTest, TestSubSetSimulationReliabilityNearestToMean)
{
    TestReliabilityMethods::testSubSetSimulationReliabilityNearestToMean();
}

TEST(ReliabilityMethodTest, TestSubSetSimulationReliabilityCenterOfGravity)
{
    TestReliabilityMethods::testSubSetSimulationReliabilityCenterOfGravity();
}

TEST(ReliabilityMethodTest, TestFDIRReliability)
{
    TestReliabilityMethods::testFDIRReliability();
}

TEST(ReliabilityMethodTest, TestDSFIReliability)
{
    TestReliabilityMethods::testDSFIReliability();
}

TEST(ReliabilityMethodTest, TestFragilityCurveIntegration)
{
    TestReliabilityMethods::testFragilityCurveIntegration();
}

TEST(ReliabilityMethodTest, TestNumericalIntegrationReliability)
{
    TestReliabilityMethods::testNumericalIntegrationReliability();
}

TEST(ReliabilityMethodTest, TestCrudeMCReliability)
{
    TestReliabilityMethods::testCrudeMonteCarloReliability();
}

TEST(ReliabilityMethodTest, TestCrudeMonteCarloProgress)
{
    TestReliabilityMethods::testCrudeMonteCarloProgress();
}

TEST(ReliabilityMethodTest, TestCrudeMonteCarloZValueProbability)
{
    TestReliabilityMethods::testCrudeMonteCarloZValueProbability();
}

TEST(ReliabilityMethodTest, testCrudeMonteCarloProbabilityInverse)
{
    TestReliabilityMethods::testCrudeMonteCarloProbabilityInverse();
}

TEST(ReliabilityMethodTest, testCrudeMCwithCopula)
{
    TestReliabilityMethods::testCrudeMonteCarloWithCopulaReliability();
}

TEST(ReliabilityMethodTest, testCrudeMCwithQualitativeProject)
{
    TestReliabilityMethods::testCrudeMonteCarloWithQualitativeProject();
}

TEST(ReliabilityMethodTest, TestImportanceSamplingZValueProbability)
{
    TestReliabilityMethods::testImportanceSamplingZValueProbability();
}

TEST(ReliabilityMethodTest, TestImportanceSamplingProbabilityInverse)
{
    TestReliabilityMethods::testImportanceSamplingProbabilityInverse();
}

TEST(ReliabilityMethodTest, TestAdaptiveImportanceSampling)
{
    TestReliabilityMethods::testAdaptiveImportanceSampling();
}

TEST(ReliabilityMethodTest, TestAdaptiveImportanceSamplingVarianceFactor)
{
    TestReliabilityMethods::testAdaptiveImportanceSamplingVarianceFactor();
}

TEST(ReliabilityMethodTest, TestAdaptiveImportanceSamplingDefaultVarianceFactor)
{
    TestReliabilityMethods::testAdaptiveImportanceSamplingDefaultVarianceFactor();
}

TEST(ReliabilityMethodTest, TestAdaptiveImportanceSamplingProbability)
{
    TestReliabilityMethods::testAdaptiveImportanceSamplingZValueProbability();
}

TEST(ReliabilityMethodTest, TestClustersAdpImpSampling)
{
    TestReliabilityMethods::testClustersAdpImpSampling();
}

TEST(ReliabilityMethodTest, TestDirSamplingTwoBranches)
{
    TestReliabilityMethods::testDirSamplingProxyModels(false, Deltares::Reliability::ModelVaryingType::Monotone, 1.0);
}

TEST(ReliabilityMethodTest, TestDirSamplingProxyModels)
{
    TestReliabilityMethods::testDirSamplingProxyModels(true, Deltares::Reliability::ModelVaryingType::Monotone, 1.0);
}

TEST(ReliabilityMethodTest, TestDirSamplingTwoBranchesNotMonotone)
{
    TestReliabilityMethods::testDirSamplingProxyModels(false, Deltares::Reliability::ModelVaryingType::Varying, 1.0);
}

TEST(ReliabilityMethodTest, TestDirSamplingProxyModelsNotMonotone)
{
    TestReliabilityMethods::testDirSamplingProxyModels(true, Deltares::Reliability::ModelVaryingType::Varying, 1.0);
}

TEST(ReliabilityMethodTest, TestDirSamplingTwoBranchesLargerStepsize)
{
    TestReliabilityMethods::testDirSamplingProxyModels(false, Deltares::Reliability::ModelVaryingType::Monotone, 3.0);
}
TEST(DistributionTests, testConditionalStochast)
{
    TestDistributions::testConditionalStochast();
}

TEST(DistributionTests, testComposite)
{
    TestDistributions::testComposite();
}

TEST(DistributionTests, testCompositeConditionalStochast)
{
    TestDistributions::testCompositeConditionalStochast();
}

TEST(DistributionTests, testCompositeConditionalTruncatedStochast)
{
    TestDistributions::testCompositeConditionalTruncatedStochast();
}

TEST(DistributionTests, testCompositeStochast)
{
    TestDistributions::testCompositeStochast();
}

TEST(DistributionTests, testCompositeTruncatedStochast)
{
    TestDistributions::testCompositeTruncatedStochast();
}

TEST(DistributionTests, testConditionalWeibull)
{
    TestDistributions::testConditionalWeibull();
}

TEST(DistributionTests, testConditionalWeibullCdfPdf)
{
    TestDistributions::testConditionalWeibullCdfPdf();
}

TEST(DistributionTests, testConditionalWeibullCdfPdf2)
{
    TestDistributions::testConditionalWeibullCdfPdf2();
}

TEST(DistributionTests, testConditionalWeibullMeanDeviation)
{
    TestDistributions::testConditionalWeibullMeanDeviation();
}

TEST(DistributionTests, testConditionalWeibullNonIntegerShape)
{
    TestDistributions::testConditionalWeibullNonIntegerShape();
}

TEST(DistributionTests, testDesignValue)
{
    TestDistributions::testDesignValue();
}

TEST(DistributionTests, testNormal)
{
    TestDistributions::testNormal();
}

TEST(DistributionTests, testLogNormal)
{
    TestDistributions::testLogNormal();
}

TEST(DistributionTests, testUniform)
{
    TestDistributions::testUniform();
}

TEST(DistributionTests, testTriangular)
{
    TestDistributions::testTriangular();
}

TEST(DistributionTests, testTrapezoidal)
{
    TestDistributions::testTrapezoidal();
}

TEST(DistributionTests, testExponential)
{
    TestDistributions::testExponential();
}

TEST(DistributionTests, testGamma)
{
    TestDistributions::testGamma();
}

TEST(DistributionTests, testBeta)
{
    TestDistributions::testBeta();
}

TEST(DistributionTests, testGumbel)
{
    TestDistributions::testGumbel();
}

TEST(DistributionTests, testWeibull)
{
    TestDistributions::testWeibull();
}

TEST(DistributionTests, testFrechet)
{
    TestDistributions::testFrechet();
}

TEST(DistributionTests, testGEV)
{
    TestDistributions::testGEV();
}

TEST(DistributionTests, testPareto)
{
    TestDistributions::testPareto();
}

TEST(DistributionTests, testGeneralizedPareto)
{
    TestDistributions::testGeneralizedPareto();
}

TEST(DistributionTests, testRayleigh)
{
    TestDistributions::testRayleigh();
}

TEST(DistributionTests, testRayleighN)
{
    TestDistributions::testRayleighN();
}

TEST(DistributionTests, testBernoulli)
{
    TestDistributions::testBernoulli();
}

TEST(DistributionTests, testPoisson)
{
    TestDistributions::testPoisson();
}

TEST(DistributionTests, testStudentT)
{
    TestDistributions::testStudentT();
}

TEST(DistributionTests, testStudentTwithInterpolation)
{
    TestDistributions::testStudentTwithInterpolation();
}

TEST(DistributionTests, testValidation)
{
    TestDistributions::testValidation();
}

TEST(DistributionTests, testVariationCoefficient)
{
    TestDistributions::testVariationCoefficient();
}

TEST(XfromUTests, testNormal)
{
    TestXfromU::TestNormal();
}

TEST(XfromUTests, testUniform)
{
    TestXfromU::TestUniform();
}

TEST(XfromUTests, testTriangular)
{
    TestXfromU::TestTriangular();
}

TEST(XfromUTests, testExponential)
{
    TestXfromU::TestExponential();
}

TEST(XfromUTests, testGumbel)
{
    TestXfromU::TestGumbel();
}

TEST(XfromUTests, testWeibull)
{
    TestXfromU::TestWeibull();
}

TEST(XfromUTests, testPareto)
{
    TestXfromU::TestPareto();
}

TEST(XfromUTests, testRayleigh)
{
    TestXfromU::TestRayleigh();
}

TEST(XfromUTests, testRayleighN)
{
    TestXfromU::TestRayleighN();
}

TEST(XfromUTests, testTruncatedNormal)
{
    TestXfromU::TestTruncatedNormal();
}

TEST(UnitTests, testStandardNormal)
{
    auto tstStdNormal = TestStandardNormal();
    tstStdNormal.allStandardNormalTests();
}

TEST(UnitTests, testSortStochast)
{
    TestStochast::testSortFragilityCurves();
}

TEST(UnitTests, testCompositeGetVariableSourceStochast)
{
    TestStochast::testCompositeGetVariableSource();
}

TEST(UnitTests, testStochastCopyFrom)
{
    TestStochast::testCopyFrom();
}

TEST(CopulasTest, testClayton)
{
    TestCopula::testClayton();
}

TEST(CopulasTest, testFrank)
{
    TestCopula::testFrank();
}

TEST(CopulasTest, testFrankExtremeTheta)
{
    TestCopula::testFrankExtremeTheta();
}

TEST(CopulasTest, testGaussian)
{
    TestCopula::testGaussian();
}

TEST(CopulasTest, testGumbel)
{
    TestCopula::testGumbel();
}

TEST(CopulasTest, testValidation)
{
    TestCopula::testValidation();
}

TEST(CopulasTest, testValidationMessages)
{
    TestCopula::testValidationMessages();
}

TEST(CopulasTest, testGaussianValidationMessages)
{
    TestCopula::testGaussianValidationMessages();
}

TEST(UnitTests, testUncCrudeMonteCarloAddOne)
{
    TestUncertainty::testCrudeMonteCarloAddOne();
}

TEST(UnitTests, testUncCrudeMonteCarloLinear)
{
    TestUncertainty::testCrudeMonteCarloLinear();
}

TEST(UnitTests, testUncCrudeMonteCarloLinearNonRepeatable)
{
    TestUncertainty::testCrudeMonteCarloLinearNonRepeatable();
}

TEST(UnitTests, testUncCrudeMonteCarloLinearOutput)
{
    TestUncertainty::testCrudeMonteCarloLinearOutput();
}

TEST(UnitTests, testUncCrudeMonteCarloLinearManySamples)
{
    TestUncertainty::testCrudeMonteCarloLinearManySamples();
}

TEST(UnitTests, testUncCrudeMonteCarloLinearAutoSamples)
{
    TestUncertainty::testCrudeMonteCarloLinearAutoSamples();
}

TEST(UnitTests, testUncImportanceSamplingAddOne)
{
    TestUncertainty::testImportanceSamplingAddOne();
}

TEST(UnitTests, testUncNumericalIntegration)
{
    TestUncertainty::testNumericalIntegration();
}

TEST(UnitTests, testUncDirectionalSampling)
{
    TestUncertainty::testDirectionalSampling();
}

TEST(UnitTests, testUncFORM)
{
    TestUncertainty::testFORM();
}

TEST(UnitTests, testUncFORMoneFragilityValueAsResult)
{
    TestUncertainty::testFORMoneFragilityValueAsResult();
}

TEST(UnitTests, testUncFOSM)
{
    TestUncertainty::testFOSM();
}

TEST(UnitTests, testSensitivity)
{
    auto tstSensitivity = TestSensitivity();
    tstSensitivity.allSensitivityTests();
}

TEST(UnitTests, testRunModel)
{
    auto tstModel = TestRunModel();
    tstModel.allModelTests();
}

TEST(UnitTests, testRandomMersenneTwister)
{
    TestRandom::mersenneTwisterTest1();
}

TEST(UnitTests, testRandomInitialization)
{
    TestRandom::initializationTest();
}

TEST(UnitTests, testRandomRepetitive)
{
    TestRandom::repetitiveTest();
}

TEST(UnitTests, testRandomTwoInstances)
{
    TestRandom::twoInstances();
}

TEST(UnitTests, testRandomIntegers)
{
    TestRandom::intTest();
}

TEST(UnitTests, testRandomIntErrorhandling)
{
    TestRandom::intErrorHandlingTest();
}

TEST(UnitTests, testShuffleInPlace)
{
    Deltares::Numeric::Test::TestShuffleItems::BasicShuffleInPlaceTest();
}

TEST(UnitTests, testGetNShuffledItems)
{
    Deltares::Numeric::Test::TestShuffleItems::BasicGetNItemsTest();
}

TEST(UnitTests, testRepeatedShuffleInPlace)
{
    Deltares::Numeric::Test::TestShuffleItems::RepeatedShuffleInPlaceTest();
}

TEST(UnitTests, testRepeatedGetNShuffledItems)
{
    Deltares::Numeric::Test::TestShuffleItems::RepeatedGetNItemsTest();
}

TEST(UnitTests, testRootfinder)
{
    auto tstRF = TestRootfinder();
    tstRF.all_rootfinder_tests();
}

TEST(UnitTests, testStatisticsCalculator)
{
    testStatisticsCalculator::allStatisticsCalculatorTests();
}

TEST(UnitTests, testVector1D)
{
    auto tstVector1D = TestVector1D();
    tstVector1D.allVector1Dtests();
}

TEST(UnitTests, testIncompleteGamma)
{
    TestSpecialFunctions::incompleteGammaTest();
}

TEST(UnitTests, testIncompleteGammaExceptionalCases)
{
    TestSpecialFunctions::incompleteGammaExceptionalCasesTest();
}

TEST(UnitTests, testCobylaOptimization)
{
    auto tstCobylaOpt = TestCobyla();
    tstCobylaOpt.allCobylaTests();
}

TEST(UnitTests, testGridSearchOptimization)
{
    auto testGridSearchOpt = TestGridSearch();
    testGridSearchOpt.allGridSearchTests();
}

TEST(UnitTests, testAPSOtestCase1)
{
    TestAdaptiveParticleSwarmOptimization::TestBeeswarm(true, true, 0.05, 7000, {5.0, 7.0});
}

TEST(UnitTests, testAPSOtestCase2)
{
    TestAdaptiveParticleSwarmOptimization::TestBeeswarm(true, true, 0.05, 6400, { 5.3, 7.8 });
}

TEST(UnitTests, testAPSOtestCase3)
{
    TestAdaptiveParticleSwarmOptimization::TestBeeswarm(true, true, 0.05, 6000, { 2.345, 8.316 });
}

TEST(UnitTests, testAPSOtestCase4)
{
    TestAdaptiveParticleSwarmOptimization::TestBeeswarm(true, true, 0.05, 7000, { 2.345, 8.316, 4.343, 6.788, 1.001 });
}

TEST(UnitTests, testAPSOtestCase5)
{
    TestAdaptiveParticleSwarmOptimization::TestBeeswarm(true, false, 0.05, 6000, { 12.0, 15.0 });
}

TEST(UnitTests, testAPSOtestCase6)
{
    TestAdaptiveParticleSwarmOptimization::TestBeeswarm(false, false, 0.4, 6000, { 25.3, -17.8 });
}

TEST(UnitTests, testAPSOtestCase7)
{
    TestAdaptiveParticleSwarmOptimization::TestBeeswarm(false, true, 0.3, 6000, { -24, -18 });
}

TEST(UnitTests, testAPSOmoveGrid)
{
    TestAdaptiveParticleSwarmOptimization::test_project_polynome_move_grid();
}

TEST(UnitTests, testAPSOevaluations)
{
    TestAdaptiveParticleSwarmOptimization::test_project_polynome_evaluations();
}

TEST(UnitTests, testApsoValidation)
{
    TestAdaptiveParticleSwarmOptimization::TestValidation();
}

TEST(UnitTests, testApsoIndicesCandidatesEliteSize1)
{
    TestAdaptiveParticleSwarmOptimization::TestIndicesCandidatesEliteSize1();
}

TEST(UnitTests, testApsoIndicesCandidatesEliteSize2)
{
    TestAdaptiveParticleSwarmOptimization::TestIndicesCandidatesEliteSize2();
}

TEST(UnitTests, testApsoIndicesCandidatesEliteSize3)
{
    TestAdaptiveParticleSwarmOptimization::TestIndicesCandidatesEliteSize3();
}

TEST(UnitTests, testApsoIndicesCandidatesEliteSize4orGreater)
{
    TestAdaptiveParticleSwarmOptimization::TestIndicesCandidatesEliteSize4orGreater();
}

TEST(UnitTests, testSearchDimensionValidation)
{
    TestAdaptiveParticleSwarmOptimization::TestSearchDimensionValidation();
}

TEST(WaartsTests, testLinearResistanceFORM)
{
    auto tester = TestWaartsLinearResistance();
    tester.WaartsFORM();
}

TEST(WaartsTests, testLinearResistanceCrudeMonteCarlo)
{
    auto tester = TestWaartsLinearResistance();
    tester.WaartsCrudeMonteCarlo();
}

TEST(WaartsTests, testLinearResistanceDirectionalSampling)
{
    auto tester = TestWaartsLinearResistance();
    tester.WaartsDirectionalSampling();
}

TEST(WaartsTests, testLinearResistanceNumericalIntegration)
{
    auto tester = TestWaartsLinearResistance();
    tester.WaartsNumericalIntegration();
}

TEST(WaartsTests, testLinearResistanceNumericalIntegrationCenterOfGravity)
{
    auto tester = TestWaartsLinearResistance();
    tester.runNumInt(Deltares::Reliability::DesignPointMethod::CenterOfGravity);
}

TEST(WaartsTests, testLinearResistanceNumericalIntegrationCenterOfAngles)
{
    auto tester = TestWaartsLinearResistance();
    tester.runNumInt(Deltares::Reliability::DesignPointMethod::CenterOfAngles);
}

TEST(WaartsTests, testLinearResistanceNumericalIntegrationNearestToMean)
{
    auto tester = TestWaartsLinearResistance();
    tester.runNumInt(Deltares::Reliability::DesignPointMethod::NearestToMean);
}

TEST(WaartsTests, testLinearResistanceImportanceSampling)
{
    auto tester = TestWaartsLinearResistance();
    tester.WaartsImportanceSampling();
}

TEST(WaartsTests, testLinearResistanceAdaptiveImportanceSampling)
{
    auto tester = TestWaartsLinearResistance();
    tester.WaartsAdaptiveImportanceSampling();
}

TEST(WaartsTests, testLinearResistanceFDIR)
{
    auto tester = TestWaartsLinearResistance();
    tester.WaartsFDIR();
}

TEST(WaartsTests, testLinearResistanceDSFI)
{
    auto tester = TestWaartsLinearResistance();
    tester.WaartsDSFI();
}

TEST(WaartsTests, testNoisyLimitStateFORM)
{
    auto tester = TestWaartsNoisyLimitState();
    tester.WaartsFORM();
}

TEST(WaartsTests, testNoisyLimitStateCrudeMonteCarlo)
{
    auto tester = TestWaartsNoisyLimitState();
    tester.WaartsCrudeMonteCarlo();
}

TEST(WaartsTests, testNoisyLimitStateDirectionalSampling)
{
    auto tester = TestWaartsNoisyLimitState();
    tester.WaartsDirectionalSampling();
}

TEST(WaartsTests, testNoisyLimitStateImportanceSampling)
{
    auto tester = TestWaartsNoisyLimitState();
    tester.WaartsImportanceSampling();
}

TEST(WaartsTests, testNoisyLimitStateAdaptiveImportanceSampling)
{
    auto tester = TestWaartsNoisyLimitState();
    tester.WaartsAdaptiveImportanceSampling();
}

TEST(WaartsTests, testNoisyLimitStateFDIR)
{
    auto tester = TestWaartsNoisyLimitState();
    tester.WaartsFDIR();
}

TEST(WaartsTests, testNoisyLimitStateDSFI)
{
    auto tester = TestWaartsNoisyLimitState();
    tester.WaartsDSFI();
}

TEST(WaartsTests, testResistanceOneQuadraticFORM)
{
    auto tester = TestWaartsResistanceOneQuadraticTerm();
    tester.WaartsFORM();
}

TEST(WaartsTests, testResistanceOneQuadraticCrudeMonteCarlo)
{
    auto tester = TestWaartsResistanceOneQuadraticTerm();
    tester.WaartsCrudeMonteCarlo();
}

TEST(WaartsTests, testResistanceOneQuadraticDirectionalSampling)
{
    auto tester = TestWaartsResistanceOneQuadraticTerm();
    tester.WaartsDirectionalSampling();
}

TEST(WaartsTests, testResistanceOneQuadraticNumericalIntegration)
{
    auto tester = TestWaartsResistanceOneQuadraticTerm();
    tester.WaartsNumericalIntegration();
}

TEST(WaartsTests, testResistanceOneQuadraticImportanceSampling)
{
    auto tester = TestWaartsResistanceOneQuadraticTerm();
    tester.WaartsImportanceSampling();
}

TEST(WaartsTests, testResistanceOneQuadraticAdaptiveImportanceSampling)
{
    auto tester = TestWaartsResistanceOneQuadraticTerm();
    tester.WaartsAdaptiveImportanceSampling();
}

TEST(WaartsTests, testResistanceOneQuadraticFDIR)
{
    auto tester = TestWaartsResistanceOneQuadraticTerm();
    tester.WaartsFDIR();
}

TEST(WaartsTests, testResistanceOneQuadraticDSFI)
{
    auto tester = TestWaartsResistanceOneQuadraticTerm();
    tester.WaartsDSFI();
}

TEST(WaartsTests, testResistanceTenQuadraticTermsFORM)
{
    auto tester = TestWaartsResistanceTenQuadraticTerms();
    tester.WaartsFORM();
}

TEST(WaartsTests, testResistanceTenQuadraticTermsCrudeMonteCarlo)
{
    auto tester = TestWaartsResistanceTenQuadraticTerms();
    tester.WaartsCrudeMonteCarlo();
}

TEST(WaartsTests, testResistanceTenQuadraticTermsDirectionalSampling)
{
    auto tester = TestWaartsResistanceTenQuadraticTerms();
    tester.WaartsDirectionalSampling();
}

TEST(WaartsTests, testResistanceTenQuadraticTermsImportanceSampling)
{
    auto tester = TestWaartsResistanceTenQuadraticTerms();
    tester.WaartsImportanceSampling();
}

TEST(WaartsTests, testResistanceTenQuadraticTermsAdaptiveImportanceSampling)
{
    auto tester = TestWaartsResistanceTenQuadraticTerms();
    tester.WaartsAdaptiveImportanceSampling();
}

TEST(WaartsTests, testResistanceTenQuadraticTermsFDIR)
{
    auto tester = TestWaartsResistanceTenQuadraticTerms();
    tester.WaartsFDIR();
}

TEST(WaartsTests, testResistanceTenQuadraticTermsDSFI)
{
    auto tester = TestWaartsResistanceTenQuadraticTerms();
    tester.WaartsDSFI();
}

TEST(WaartsTests, testResistance25QuadraticTermsFORM)
{
    auto tester = TestWaartsResistance25QuadraticTerms();
    tester.WaartsFORM();
}

TEST(WaartsTests, testResistance25QuadraticTermsCrudeMonteCarlo)
{
    auto tester = TestWaartsResistance25QuadraticTerms();
    tester.WaartsCrudeMonteCarlo();
}

TEST(WaartsTests, testResistance25QuadraticTermsDirectionalSampling)
{
    auto tester = TestWaartsResistance25QuadraticTerms();
    tester.WaartsDirectionalSampling();
}

TEST(WaartsTests, testResistance25QuadraticTermsImportanceSampling)
{
    auto tester = TestWaartsResistance25QuadraticTerms();
    tester.WaartsImportanceSampling();
}

TEST(WaartsTests, testResistance25QuadraticTermsAdaptiveImportanceSampling)
{
    auto tester = TestWaartsResistance25QuadraticTerms();
    tester.WaartsAdaptiveImportanceSampling();
}

TEST(WaartsTests, testResistance25QuadraticTermsFDIR)
{
    auto tester = TestWaartsResistance25QuadraticTerms();
    tester.WaartsFDIR();
}

TEST(WaartsTests, testResistance25QuadraticTermsDSFI)
{
    auto tester = TestWaartsResistance25QuadraticTerms();
    tester.WaartsDSFI();
}

TEST(WaartsTests, testConvexFailureDomainFORM)
{
    auto tester = TestWaartsConvexFailureDomain();
    tester.WaartsFORM();
}

TEST(WaartsTests, testConvexFailureDomainCrudeMonteCarlo)
{
    auto tester = TestWaartsConvexFailureDomain();
    tester.WaartsCrudeMonteCarlo();
}

TEST(WaartsTests, testConvexFailureDomainDirectionalSampling)
{
    auto tester = TestWaartsConvexFailureDomain();
    tester.WaartsDirectionalSampling();
}

TEST(WaartsTests, testConvexFailureDomainNumericalIntegration)
{
    auto tester = TestWaartsConvexFailureDomain();
    tester.WaartsNumericalIntegration();
}

TEST(WaartsTests, testConvexFailureDomainImportanceSampling)
{
    auto tester = TestWaartsConvexFailureDomain();
    tester.WaartsImportanceSampling();
}

TEST(WaartsTests, testConvexFailureDomainAdaptiveImportanceSampling)
{
    auto tester = TestWaartsConvexFailureDomain();
    tester.WaartsAdaptiveImportanceSampling();
}

TEST(WaartsTests, testConvexFailureDomainFDIR)
{
    auto tester = TestWaartsConvexFailureDomain();
    tester.WaartsFDIR();
}

TEST(WaartsTests, testConvexFailureDomainDSFI)
{
    auto tester = TestWaartsConvexFailureDomain();
    tester.WaartsDSFI();
}

TEST(WaartsTests, testOblateSpheroidFORM)
{
    auto tester = TestWaartsOblateSpheroid();
    tester.WaartsFORM();
}

TEST(WaartsTests, testOblateSpheroidCrudeMonteCarlo)
{
    auto tester = TestWaartsOblateSpheroid();
    tester.WaartsCrudeMonteCarlo();
}

TEST(WaartsTests, testOblateSpheroidDirectionalSampling)
{
    auto tester = TestWaartsOblateSpheroid();
    tester.WaartsDirectionalSampling();
}

TEST(WaartsTests, testOblateSpheroidImportanceSampling)
{
    auto tester = TestWaartsOblateSpheroid();
    tester.WaartsImportanceSampling();
}

TEST(WaartsTests, testOblateSpheroidAdaptiveImportanceSampling)
{
    auto tester = TestWaartsOblateSpheroid();
    tester.WaartsAdaptiveImportanceSampling();
}

TEST(WaartsTests, testOblateSpheroidFDIR)
{
    auto tester = TestWaartsOblateSpheroid();
    tester.WaartsFDIR();
}

TEST(WaartsTests, testOblateSpheroidDSFI)
{
    auto tester = TestWaartsOblateSpheroid();
    tester.WaartsDSFI();
}

TEST(WaartsTests, testSaddleSurfaceFORM)
{
    auto tester = TestWaartsSaddleSurface();
    tester.WaartsFORM();
}

TEST(WaartsTests, testSaddleSurfaceCrudeMonteCarlo)
{
    auto tester = TestWaartsSaddleSurface();
    tester.WaartsCrudeMonteCarlo();
}

TEST(WaartsTests, testSaddleSurfaceDirectionalSampling)
{
    auto tester = TestWaartsSaddleSurface();
    tester.WaartsDirectionalSampling();
}

TEST(WaartsTests, testSaddleSurfaceNumericalIntegration)
{
    auto tester = TestWaartsSaddleSurface();
    tester.WaartsNumericalIntegration();
}

TEST(WaartsTests, testSaddleSurfaceImportanceSampling)
{
    auto tester = TestWaartsSaddleSurface();
    tester.WaartsImportanceSampling();
}

TEST(WaartsTests, testSaddleSurfaceAdaptiveImportanceSampling)
{
    auto tester = TestWaartsSaddleSurface();
    tester.WaartsAdaptiveImportanceSampling();
}

TEST(WaartsTests, testSaddleSurfaceFDIR)
{
    auto tester = TestWaartsSaddleSurface();
    tester.WaartsFDIR();
}

TEST(WaartsTests, testSaddleSurfaceDSFI)
{
    auto tester = TestWaartsSaddleSurface();
    tester.WaartsDSFI();
}

TEST(WaartsTests, testDiscontinuousFORM)
{
    auto tester = TestWaartsDiscontinuousLimitState();
    tester.WaartsFORM();
}

TEST(WaartsTests, testDiscontinuousCrudeMonteCarlo)
{
    auto tester = TestWaartsDiscontinuousLimitState();
    tester.WaartsCrudeMonteCarlo();
}

TEST(WaartsTests, testDiscontinuousDirectionalSampling)
{
    auto tester = TestWaartsDiscontinuousLimitState();
    tester.WaartsDirectionalSampling();
}

TEST(WaartsTests, testDiscontinuousNumericalIntegration)
{
    auto tester = TestWaartsDiscontinuousLimitState();
    tester.WaartsNumericalIntegration();
}

TEST(WaartsTests, testDiscontinuousImportanceSampling)
{
    auto tester = TestWaartsDiscontinuousLimitState();
    tester.WaartsImportanceSampling();
}

TEST(WaartsTests, testDiscontinuousAdaptiveImportanceSampling)
{
    auto tester = TestWaartsDiscontinuousLimitState();
    tester.WaartsAdaptiveImportanceSampling();
}

TEST(WaartsTests, testDiscontinuousFDIR)
{
    auto tester = TestWaartsDiscontinuousLimitState();
    tester.WaartsFDIR();
}

TEST(WaartsTests, testDiscontinuousDSFI)
{
    auto tester = TestWaartsDiscontinuousLimitState();
    tester.WaartsDSFI();
}

TEST(WaartsTests, testTwoBranchesFORM)
{
    auto tester = TestWaartsTwoBranches();
    tester.WaartsFORM();
}

TEST(WaartsTests, testTwoBranchesCrudeMonteCarlo)
{
    auto tester = TestWaartsTwoBranches();
    tester.WaartsCrudeMonteCarlo();
}

TEST(WaartsTests, testTwoBranchesDirectionalSampling)
{
    auto tester = TestWaartsTwoBranches();
    tester.WaartsDirectionalSampling();
}

TEST(WaartsTests, testTwoBranchesNumericalIntegration)
{
    auto tester = TestWaartsTwoBranches();
    tester.WaartsNumericalIntegration();
}

TEST(WaartsTests, testTwoBranchesAdaptiveImportanceSampling)
{
    auto tester = TestWaartsTwoBranches();
    tester.WaartsAdaptiveImportanceSampling();
}

TEST(WaartsTests, testTwoBranchesFDIR)
{
    auto tester = TestWaartsTwoBranches();
    tester.WaartsFDIR();
}

TEST(WaartsTests, testTwoBranchesDSFI)
{
    auto tester = TestWaartsTwoBranches();
    tester.WaartsDSFI();
}

TEST(WaartsTests, testConcaveFailureDomainFORM)
{
    auto tester = TestWaartsConcaveFailureDomain();
    tester.WaartsFORM();
}

TEST(WaartsTests, testConcaveFailureDomainCrudeMonteCarlo)
{
    auto tester = TestWaartsConcaveFailureDomain();
    tester.WaartsCrudeMonteCarlo();
}

TEST(WaartsTests, testConcaveFailureDomainDirectionalSampling)
{
    auto tester = TestWaartsConcaveFailureDomain();
    tester.WaartsDirectionalSampling();
}

TEST(WaartsTests, testConcaveFailureDomainNumericalIntegration)
{
    auto tester = TestWaartsConcaveFailureDomain();
    tester.WaartsNumericalIntegration();
}

TEST(WaartsTests, testConcaveFailureDomainImportanceSampling)
{
    auto tester = TestWaartsConcaveFailureDomain();
    tester.WaartsImportanceSampling();
}

TEST(WaartsTests, testConcaveFailureDomainAdaptiveImportanceSampling)
{
    auto tester = TestWaartsConcaveFailureDomain();
    tester.WaartsAdaptiveImportanceSampling();
}

TEST(WaartsTests, testConcaveFailureDomainFDIR)
{
    auto tester = TestWaartsConcaveFailureDomain();
    tester.WaartsFDIR();
}

TEST(WaartsTests, testConcaveFailureDomainDSFI)
{
    auto tester = TestWaartsConcaveFailureDomain();
    tester.WaartsDSFI();
}

TEST(WaartsTests, testSeriesSystemFORM)
{
    auto tester = TestWaartsSeriesSystem();
    tester.WaartsFORM();
}

TEST(WaartsTests, testSeriesSystemCrudeMonteCarlo)
{
    auto tester = TestWaartsSeriesSystem();
    tester.WaartsCrudeMonteCarlo();
}

TEST(WaartsTests, testSeriesSystemDirectionalSampling)
{
    auto tester = TestWaartsSeriesSystem();
    tester.WaartsDirectionalSampling();
}

TEST(WaartsTests, testSeriesSystemNumericalIntegration)
{
    auto tester = TestWaartsSeriesSystem();
    tester.WaartsNumericalIntegration();
}

TEST(WaartsTests, testSeriesSystemImportanceSampling)
{
    auto tester = TestWaartsSeriesSystem();
    tester.WaartsImportanceSampling();
}

TEST(WaartsTests, testSeriesSystemAdaptiveImportanceSampling)
{
    auto tester = TestWaartsSeriesSystem();
    tester.WaartsAdaptiveImportanceSampling();
}

TEST(WaartsTests, testSeriesSystemDomainFDIR)
{
    auto tester = TestWaartsSeriesSystem();
    tester.WaartsFDIR();
}

TEST(WaartsTests, testSeriesSystemDomainDSFI)
{
    auto tester = TestWaartsSeriesSystem();
    tester.WaartsDSFI();
}

TEST(WaartsTests, testParallelSystemFORM)
{
    auto tester = TestWaartsParallelSystem();
    tester.WaartsFORM();
}

TEST(WaartsTests, testParallelSystemCrudeMonteCarlo)
{
    auto tester = TestWaartsParallelSystem();
    tester.WaartsCrudeMonteCarlo();
}

TEST(WaartsTests, testParallelSystemDirectionalSampling)
{
    auto tester = TestWaartsParallelSystem();
    tester.WaartsDirectionalSampling();
}

TEST(WaartsTests, testParallelSystemImportanceSampling)
{
    auto tester = TestWaartsParallelSystem();
    tester.WaartsImportanceSampling();
}

TEST(WaartsTests, testParallelSystemAdaptiveImportanceSampling)
{
    auto tester = TestWaartsParallelSystem();
    tester.WaartsAdaptiveImportanceSampling();
}

TEST(WaartsTests, testParallelSystemDomainFDIR)
{
    auto tester = TestWaartsParallelSystem();
    tester.WaartsFDIR();
}

TEST(WaartsTests, testParallelSystemDomainDSFI)
{
    auto tester = TestWaartsParallelSystem();
    tester.WaartsDSFI();
}

TEST(WaartsTests, testResistance25QuadraticTermsSparseFORM)
{
    auto tester = TestWaartsResistance25QuadraticTermsSparse();
    tester.WaartsFORM();
}

TEST(WaartsTests, testResistance25QuadraticTermsSparseCrudeMonteCarlo)
{
    auto tester = TestWaartsResistance25QuadraticTermsSparse();
    tester.WaartsCrudeMonteCarlo();
}

TEST(WaartsTests, testResistance25QuadraticTermsSparseDirectionalSampling)
{
    auto tester = TestWaartsResistance25QuadraticTermsSparse();
    tester.WaartsDirectionalSampling();
}

TEST(WaartsTests, testResistance25QuadraticTermsSparseImportanceSampling)
{
    auto tester = TestWaartsResistance25QuadraticTermsSparse();
    tester.WaartsImportanceSampling();
}

TEST(WaartsTests, testResistance25QuadraticTermsSparseAdaptiveImportanceSampling)
{
    auto tester = TestWaartsResistance25QuadraticTermsSparse();
    tester.WaartsAdaptiveImportanceSampling();
}

TEST(WaartsTests, testResistance25QuadraticTermsSparseFDIR)
{
    auto tester = TestWaartsResistance25QuadraticTermsSparse();
    tester.WaartsFDIR();
}

TEST(WaartsTests, testResistance25QuadraticTermsSparseDSFI)
{
    auto tester = TestWaartsResistance25QuadraticTermsSparse();
    tester.WaartsDSFI();
}

TEST(UnitTests, testProjectHandlerGetSetMessage)
{
    UnitTestProjectHandler::TestSetAndGetMessage();
}

TEST(UnitTests, testProjectHandlerStandardNormal)
{
    UnitTestProjectHandler::TestStandardNormal();
}

TEST(UnitTests, testProjectHandlerProbabilityValue)
{
    UnitTestProjectHandler::TestProbabilityValue();
}

TEST(UnitTests, testProjectHandlerStochast)
{
    UnitTestProjectHandler::TestStochast();
}

TEST(UnitTests, testProjectHandlerCopula)
{
    UnitTestProjectHandler::TestCopula();
}

TEST(UnitTests, testProjectHandlerSettings)
{
    UnitTestProjectHandler::TestSettings();
}

TEST(UnitTests, testProjectHandlerProxySettings)
{
    UnitTestProjectHandler::TestProxySettings();
}

TEST(UnitTests, testProjectEntries)
{
    UnitTestProjectHandler::TestProjectEntries();
}

TEST(UnitTests, testCreateDestroyAllEntries)
{
    UnitTestProjectHandler::TestCreateDestroyAllEntries();
}

TEST(IntegrationTests, testProjectHandlerRunProject)
{
    IntegrationTestProjectHandler::TestRunProject();
}

TEST(IntegrationTests, testProjectHandlerReliabilityProjectSequentialZ)
{
    using namespace Deltares::Probabilistic::Test;
    IntegrationTestProjectHandler::TestReliabilityProject(defineZFuncs::onlySequential);
}

TEST(IntegrationTests, testProjectHandlerReliabilityProjectParallelZ)
{
    using namespace Deltares::Probabilistic::Test;
    IntegrationTestProjectHandler::TestReliabilityProject(defineZFuncs::onlyParallel);
}

TEST(IntegrationTests, testProjectHandlerReliabilityProjectBothZfuncs)
{
    using namespace Deltares::Probabilistic::Test;
    IntegrationTestProjectHandler::TestReliabilityProject(defineZFuncs::both);
}

TEST(IntegrationTests, testProjectHandlerReliabilityProjectCMC)
{
    IntegrationTestProjectHandler::TestReliabilityProjectCMC();
}

TEST(IntegrationTests, testProjectHandlerSensitivityProject)
{
    IntegrationTestProjectHandler::TestSensitivityProject();
}

TEST(IntegrationTests, testProjectHandlerUncertaintyProject)
{
    IntegrationTestProjectHandler::TestUncertaintyProject();
}

TEST(IntegrationTests, testProjectHandlerRunProjectMultipleOutput)
{
    IntegrationTestProjectHandler::TestRunProjectMultipleOutput();
}

TEST(IntegrationTests, testProjectHandlerCombine)
{
    IntegrationTestProjectHandler::TestCombineProject();
}

TEST(IntegrationTests, testProjectHandlerReliabilityZValues)
{
    IntegrationTestProjectHandler::TestReliabilityProjectZValues();
}
