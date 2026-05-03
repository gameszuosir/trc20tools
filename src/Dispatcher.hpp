#pragma once

#ifdef HAVE_OPENCL
#include <CL/cl.h>
#endif
#include <iosfwd>
#include <string>
#include <vector>
#include <memory>
#include "MatchRule.hpp"

namespace trc20tools {

struct Result {
    std::string address;
    std::string privateKey;
    bool found;
};

class Dispatcher {
public:
    Dispatcher();
    ~Dispatcher();

    bool init(const std::string& prefix, int deviceId = 0);
    bool init(const MatchRule& rule, int deviceId = 0);
    bool init(const MatchRule& rule, int deviceId, size_t threads);
    void run();
    void runBatch(size_t count);
    void stop();
    Result getResult() const { return m_result; }
    std::vector<Result> getResults() const { return m_results; }

    /** 最近一次成功 init 后的加速方式说明（GPU OpenCL 或 CPU）。 */
    const std::string& accelerationSummary() const { return m_accelerationSummary; }

    /** 列出 OpenCL GPU；若未编译 OpenCL 则打印提示并返回 -1；否则返回 GPU 数量。 */
    static int listAcceleratorDevices(std::ostream& os);

private:
#ifdef HAVE_OPENCL
    bool tryInitOpenClGpu(int deviceId, size_t threadOverride);
#endif
    class Device {
    public:
#ifdef HAVE_OPENCL
        Device(cl_device_id deviceId);
#else
        Device(void* deviceId);
#endif
        ~Device();

        bool init(const std::string& prefix);
        bool init(const MatchRule& rule);
        bool init(const MatchRule& rule, size_t threads);
        void setTargetCount(size_t count) { m_targetCount = count; }
        void run();
        void runBatch(size_t count);
        void stop();
        Result getResult() const { return m_result; }
        std::vector<Result> getResults() const { return m_results; }

    private:
#ifdef HAVE_OPENCL
        struct cl_ulong4 {
            unsigned long long s[4];
        };
        cl_ulong4 createSeed(); // 修复后的安全随机种子生成
        bool loadKernel();
        bool createContext();
        void cleanup();

        cl_device_id m_deviceId;
        cl_context m_context;
        cl_command_queue m_queue;
        cl_program m_program;
        cl_kernel m_kernel;
        
        cl_mem m_seedBuffer;
        cl_mem m_resultBuffer;
        cl_mem m_privateKeyBuffer;
        cl_mem m_publicKeyBuffer;
        cl_mem m_addressBuffer;
        cl_mem m_foundFlagBuffer;
        cl_mem m_prefixBuffer;
        size_t m_numWorkItems = 0;
        size_t m_localWorkSize = 256;
#else
        struct cl_ulong4 {
            unsigned long long s[4];
        };
        cl_ulong4 createSeed(); // 修复后的安全随机种子生成
        void cleanup();
        void* m_deviceId;
#endif
        
        std::string m_prefix;
        MatchRule m_rule;
        Result m_result;
        std::vector<Result> m_results;
        bool m_running;
        bool m_found;
        size_t m_targetCount = 1;
    };

    std::vector<std::unique_ptr<Device>> m_devices;
    std::string m_prefix;
    std::string m_accelerationSummary;
    MatchRule m_rule;
    bool m_running;
    Result m_result;
    std::vector<Result> m_results;
    size_t m_targetCount = 1;
};

} // namespace trc20tools

