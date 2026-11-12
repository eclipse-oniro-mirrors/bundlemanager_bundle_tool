/*
 * Copyright (c) 2026 Huawei Device Co., Ltd.
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *     http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */

#include <gtest/gtest.h>

#include <initializer_list>
#include <memory>
#include <string>
#include <vector>

#define private public
#define protected public
#include "bundle_test_tool.h"
#undef protected
#undef private
#include "interfaces/hap_verify.h"

using namespace testing::ext;
using namespace OHOS;
using namespace OHOS::AppExecFwk;
namespace Verify = OHOS::Security::Verify;

namespace {
int g_calls = 0;
int32_t g_result = Verify::VERIFY_SUCCESS;
Verify::VerifyParams g_params;
}

namespace OHOS::Security::Verify {
// Override the library entry in this test executable to exercise the command without device trust state.
int32_t VerifyOrParseHapPermission(const VerifyParams& params, BootstrapInfo& bootstrap,
    ProvisionInfo& provision, bool& changed)
{
    (void)provision;
    ++g_calls;
    g_params = params;
    changed = g_result == VERIFY_SUCCESS;
    bootstrap.moduleRaw = "{}";
    return g_result;
}
}

class BundleTestToolAppverifyTest : public testing::Test {
public:
    void SetUp() override
    {
        g_calls = 0;
        g_result = Verify::VERIFY_SUCCESS;
        g_params = Verify::VerifyParams {};
    }
    std::unique_ptr<BundleTestTool> Command(std::initializer_list<std::string> options)
    {
        args_ = {"bundle_test_tool", "verifyHapPermission"};
        args_.insert(args_.end(), options.begin(), options.end());
        argv_.clear();
        for (auto& arg : args_) {
            argv_.push_back(&arg[0]);
        }
        argv_.push_back(nullptr);
        return std::make_unique<BundleTestTool>(static_cast<int>(args_.size()), argv_.data());
    }
private:
    std::vector<std::string> args_;
    std::vector<char*> argv_;
};

HWTEST_F(BundleTestToolAppverifyTest, FullVerification, TestSize.Level1)
{
    auto command = Command({"-p", "/data/local/tmp/large.hap", "-c", "/data/local/tmp/certs"});
    EXPECT_EQ(command->RunAsVerifyHapPermissionCommand(), ERR_OK);
    EXPECT_EQ(g_calls, 1);
    EXPECT_EQ(g_params.filePath, "/data/local/tmp/large.hap");
    EXPECT_EQ(g_params.certPath, "/data/local/tmp/certs");
    EXPECT_EQ(g_params.type, Verify::VerifyType::All);
    EXPECT_TRUE(g_params.verifyEnterpriseResign);
    EXPECT_NE(command->resultReceiver_.find("ret=0, type=All, isChanged=1"), std::string::npos);
    EXPECT_NE(command->resultReceiver_.find("moduleRawSize=2"), std::string::npos);
}

HWTEST_F(BundleTestToolAppverifyTest, DefaultCertificateDirectory, TestSize.Level1)
{
    auto command = Command({"-p", "/data/local/tmp/large.hap"});
    EXPECT_EQ(command->RunAsVerifyHapPermissionCommand(), ERR_OK);
    EXPECT_EQ(g_calls, 1);
    EXPECT_TRUE(g_params.certPath.empty());
}

HWTEST_F(BundleTestToolAppverifyTest, PropagatesVerificationFailure, TestSize.Level1)
{
    g_result = Verify::VERIFY_INTEGRITY_FAIL;
    auto command = Command({"-p", "/data/local/tmp/damaged.hap"});
    EXPECT_EQ(command->RunAsVerifyHapPermissionCommand(), ERR_INVALID_VALUE);
    EXPECT_EQ(g_calls, 1);
    EXPECT_NE(command->resultReceiver_.find("ret=-8"), std::string::npos);
    EXPECT_NE(command->resultReceiver_.find("VERIFY_FAILED"), std::string::npos);
    EXPECT_EQ(command->resultReceiver_.find("VERIFY_SUCCESS"), std::string::npos);
}

HWTEST_F(BundleTestToolAppverifyTest, HelpDoesNotVerify, TestSize.Level1)
{
    auto command = Command({"-h"});
    EXPECT_EQ(command->RunAsVerifyHapPermissionCommand(), ERR_OK);
    EXPECT_EQ(g_calls, 0);
    EXPECT_NE(command->resultReceiver_.find("usage:"), std::string::npos);
}

HWTEST_F(BundleTestToolAppverifyTest, RejectsInvalidArguments, TestSize.Level1)
{
    for (const auto& options : std::vector<std::vector<std::string>> {
        {}, {"-p"}, {"-c", "/certs"}, {"-p", "-h"}, {"-p", ""},
        {"-p", "/a.hap", "-p", "/b.hap"}, {"-p", "/a.hap", "-c"},
        {"-p", "/a.hap", "-c", "/x", "-c", "/y"}, {"-p", "/a.hap", "--fast"}}) {
        auto command = Command({});
        command->argList_ = options;
        EXPECT_EQ(command->RunAsVerifyHapPermissionCommand(), ERR_INVALID_VALUE);
        EXPECT_EQ(g_calls, 0);
        EXPECT_NE(command->resultReceiver_.find("usage:"), std::string::npos);
    }
}

HWTEST_F(BundleTestToolAppverifyTest, DispatchesWithoutBmsProxies, TestSize.Level1)
{
    auto command = Command({"-p", "/data/local/tmp/large.hap"});
    EXPECT_EQ(command->Init(), ERR_OK);
    const std::string output = command->ExecCommand();
    EXPECT_EQ(g_calls, 1);
    EXPECT_NE(output.find("VERIFY_SUCCESS"), std::string::npos);
}
