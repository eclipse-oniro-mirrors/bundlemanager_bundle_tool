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
#include "bms_extension_data_mgr.h"
#include "interfaces/hap_verify.h"
#include "provision/provision_verify.h"

using namespace testing::ext;
using namespace OHOS;
using namespace OHOS::AppExecFwk;
namespace Verify = OHOS::Security::Verify;

namespace {
int g_calls = 0;
int g_deviceChecks = 0;
bool g_detected = false;
bool g_rd = false;
Verify::DevMode g_mode = Verify::DevMode::DEFAULT;
int32_t g_result = Verify::VERIFY_SUCCESS;
Verify::VerifyParams g_params;
int g_profileCalls = 0;
std::string g_profilePath;
bool g_profileReadFile = false;
}

namespace OHOS::AppExecFwk {
bool BmsExtensionDataMgr::IsRdDevice()
{
    ++g_deviceChecks;
    return g_detected;
}
}

namespace OHOS::Security::Verify {
void SetDevMode(DevMode mode)
{
    g_mode = mode;
}

void SetRdDevice(bool rd)
{
    g_rd = rd;
}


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

int32_t ParseHapProfile(const std::string& filePath, HapVerifyResult&, bool readFile)
{
    ++g_profileCalls;
    g_profilePath = filePath;
    g_profileReadFile = readFile;
    return g_result;
}
}

class BundleTestToolAppverifyTest : public testing::Test {
public:
    void SetUp() override
    {
        g_calls = 0;
        g_deviceChecks = 0;
        g_detected = false;
        g_rd = false;
        g_mode = Verify::DevMode::DEFAULT;
        g_result = Verify::VERIFY_SUCCESS;
        g_params = Verify::VerifyParams {};
        g_profileCalls = 0;
        g_profilePath.clear();
        g_profileReadFile = true;
    }
    std::unique_ptr<BundleTestTool> Command(std::initializer_list<std::string> options,
        const std::string& name = "verifyHapPermission")
    {
        args_ = {"bundle_test_tool", name};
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
    EXPECT_EQ(g_deviceChecks, 0);
}

HWTEST_F(BundleTestToolAppverifyTest, DetectDeviceBeforeVerification, TestSize.Level1)
{
    g_detected = true;
    auto command = Command({"-e", "-p", "/test.hap", "-c", "/certs"});
    EXPECT_EQ(command->RunAsVerifyHapPermissionCommand(), ERR_OK);
    EXPECT_EQ(g_deviceChecks, 1);
    EXPECT_EQ(g_calls, 1);
    EXPECT_TRUE(g_rd);
    EXPECT_EQ(g_mode, Verify::DevMode::DEV);
    EXPECT_EQ(g_params.certPath, "/certs");
    EXPECT_TRUE(g_params.verifyEnterpriseResign);
}

HWTEST_F(BundleTestToolAppverifyTest, UnconfirmedDeviceKeepsDefaults, TestSize.Level1)
{
    auto command = Command({"-p", "/test.hap", "-e"});
    EXPECT_EQ(command->RunAsVerifyHapPermissionCommand(), ERR_OK);
    EXPECT_EQ(g_deviceChecks, 1);
    EXPECT_EQ(g_calls, 1);
    EXPECT_FALSE(g_rd);
    EXPECT_EQ(g_mode, Verify::DevMode::DEFAULT);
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
        {"-e"}, {"-p", "/a.hap", "-e", "-e"}, {"-p", "/a.hap", "-e", "1"},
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

HWTEST_F(BundleTestToolAppverifyTest, ParsesProfileWithoutBmsProxies, TestSize.Level1)
{
    auto command = Command({"-p", "/data/local/tmp/large.hap"}, "parseHapProfile");
    EXPECT_EQ(command->Init(), ERR_OK);
    const std::string output = command->ExecCommand();
    EXPECT_EQ(g_profileCalls, 1);
    EXPECT_EQ(g_profilePath, "/data/local/tmp/large.hap");
    EXPECT_FALSE(g_profileReadFile);
    EXPECT_NE(output.find("ParseHapProfile ret=0"), std::string::npos);
    EXPECT_NE(output.find("PARSE_SUCCESS"), std::string::npos);
}

HWTEST_F(BundleTestToolAppverifyTest, ReportsProfileParseFailure, TestSize.Level1)
{
    g_result = Verify::PROFILE_PARSE_FAIL;
    auto command = Command({"-p", "/data/local/tmp/damaged.hap"}, "parseHapProfile");
    EXPECT_EQ(command->RunAsParseHapProfileCommand(), ERR_INVALID_VALUE);
    EXPECT_EQ(g_profileCalls, 1);
    EXPECT_NE(command->resultReceiver_.find("ParseHapProfile ret=" + std::to_string(g_result)), std::string::npos);
    EXPECT_NE(command->resultReceiver_.find("PARSE_FAILED"), std::string::npos);
}

HWTEST_F(BundleTestToolAppverifyTest, ProfileHelpAndInvalidArguments, TestSize.Level1)
{
    auto help = Command({"-h"}, "parseHapProfile");
    EXPECT_EQ(help->RunAsParseHapProfileCommand(), ERR_OK);
    EXPECT_NE(help->resultReceiver_.find("usage: bundle_test_tool parseHapProfile"), std::string::npos);

    auto invalid = Command({"-p", "-h"}, "parseHapProfile");
    EXPECT_EQ(invalid->RunAsParseHapProfileCommand(), ERR_INVALID_VALUE);
    EXPECT_NE(invalid->resultReceiver_.find("usage: bundle_test_tool parseHapProfile"), std::string::npos);
    EXPECT_EQ(g_profileCalls, 0);
}
