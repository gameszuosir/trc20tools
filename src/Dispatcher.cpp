#include "Dispatcher.hpp"
#include "Address.hpp"
#include "Base58.hpp"
#include "SHA256.hpp"
#include <iostream>
#include <random>
#include <thread>
#include <chrono>
#include <fstream>
#include <sstream>
#include <iomanip>
#include <cstring>
#include <vector>
#include <utility>
#ifdef _WIN32
#include <windows.h>
#else
#include <unistd.h>
#include <limits.h>
#endif

namespace trc20tools {

#ifdef HAVE_OPENCL
namespace {

bool collectOpenClGpus(std::vector<std::pair<cl_platform_id, cl_device_id>>& out) {
    out.clear();
    cl_uint numPlatforms = 0;
    if (clGetPlatformIDs(0, nullptr, &numPlatforms) != CL_SUCCESS || numPlatforms == 0)
        return false;
    std::vector<cl_platform_id> platforms(numPlatforms);
    if (clGetPlatformIDs(numPlatforms, platforms.data(), nullptr) != CL_SUCCESS)
        return false;
    for (cl_platform_id platform : platforms) {
        cl_uint numDevices = 0;
        if (clGetDeviceIDs(platform, CL_DEVICE_TYPE_GPU, 0, nullptr, &numDevices) != CL_SUCCESS || numDevices == 0)
            continue;
        std::vector<cl_device_id> devices(numDevices);
        if (clGetDeviceIDs(platform, CL_DEVICE_TYPE_GPU, numDevices, devices.data(), nullptr) != CL_SUCCESS)
            continue;
        for (cl_uint d = 0; d < numDevices; ++d)
            out.emplace_back(platform, devices[d]);
    }
    return !out.empty();
}

} // namespace
#endif

// 修复后的安全随机种子生成函数
Dispatcher::Device::cl_ulong4 Dispatcher::Device::createSeed() {
#ifdef DEBUG
    cl_ulong4 r;
    r.s[0] = 1;
    r.s[1] = 1;
    r.s[2] = 1;
    r.s[3] = 1;
    return r;
#else
    // Fix profanity seed create bug, ref: https://medium.com/amber-group/exploiting-the-profanity-flaw-e986576de7ab
    std::random_device rd;
    std::mt19937_64 eng1(rd());
    std::mt19937_64 eng2(rd());
    std::mt19937_64 eng3(rd());
    std::mt19937_64 eng4(rd());
    std::uniform_int_distribution<unsigned long long> distr;

    cl_ulong4 r;
    r.s[0] = distr(eng1);
    r.s[1] = distr(eng2);
    r.s[2] = distr(eng3);
    r.s[3] = distr(eng4);
    return r;
#endif
}

Dispatcher::Device::Device(
#ifdef HAVE_OPENCL
    cl_device_id deviceId
#else
    void* deviceId
#endif
) 
#ifdef HAVE_OPENCL
    : m_deviceId(deviceId)
    , m_context(nullptr)
    , m_queue(nullptr)
    , m_program(nullptr)
    , m_kernel(nullptr)
    , m_seedBuffer(nullptr)
    , m_resultBuffer(nullptr)
    , m_running(false)
    , m_found(false)
#else
    : m_deviceId(deviceId)
    , m_running(false)
    , m_found(false)
#endif
{
}

Dispatcher::Device::~Device() {
    cleanup();
}

#ifdef HAVE_OPENCL
bool Dispatcher::Device::createContext() {
    cl_int err;
    m_context = clCreateContext(nullptr, 1, &m_deviceId, nullptr, nullptr, &err);
    if (err != CL_SUCCESS) {
        std::cerr << "Failed to create OpenCL context: " << err << std::endl;
        return false;
    }

    m_queue = clCreateCommandQueue(m_context, m_deviceId, 0, &err);
    if (err != CL_SUCCESS) {
        std::cerr << "Failed to create command queue: " << err << std::endl;
        return false;
    }

    return true;
}
#endif

#ifdef HAVE_OPENCL
bool Dispatcher::Device::loadKernel() {
    std::vector<std::string> searchPaths;
    
    // 获取可执行文件所在目录
#ifdef _WIN32
    char exePath[MAX_PATH];
    if (GetModuleFileNameA(nullptr, exePath, MAX_PATH) != 0) {
        std::string exeDir = exePath;
        size_t lastSlash = exeDir.find_last_of("\\/");
        if (lastSlash != std::string::npos) {
            exeDir = exeDir.substr(0, lastSlash + 1);
            searchPaths.push_back(exeDir + "vanity.cl");
            searchPaths.push_back(exeDir + "kernel/vanity.cl");
            // 尝试父目录（build/Release -> build）
            size_t parentSlash = exeDir.find_last_of("\\/", lastSlash - 1);
            if (parentSlash != std::string::npos) {
                std::string parentDir = exeDir.substr(0, parentSlash + 1);
                searchPaths.push_back(parentDir + "vanity.cl");
                searchPaths.push_back(parentDir + "kernel/vanity.cl");
            }
        }
    }
#else
    char exePath[PATH_MAX];
    ssize_t count = readlink("/proc/self/exe", exePath, PATH_MAX);
    if (count != -1) {
        exePath[count] = '\0';
        std::string exeDir = exePath;
        size_t lastSlash = exeDir.find_last_of("/");
        if (lastSlash != std::string::npos) {
            exeDir = exeDir.substr(0, lastSlash + 1);
            searchPaths.push_back(exeDir + "vanity.cl");
            searchPaths.push_back(exeDir + "kernel/vanity.cl");
        }
    }
#endif
    
    // 添加当前目录和相对路径
    searchPaths.push_back("vanity.cl");
    searchPaths.push_back("kernel/vanity.cl");
    searchPaths.push_back("../kernel/vanity.cl");
    searchPaths.push_back("../../kernel/vanity.cl");
    searchPaths.push_back("../../../kernel/vanity.cl");
    
    // 尝试从项目根目录查找（build/Release -> 项目根目录）
#ifdef _WIN32
    if (GetModuleFileNameA(nullptr, exePath, MAX_PATH) != 0) {
        std::string projectRoot = exePath;
        // 从 build/Release/trc20tools.exe 回溯到项目根目录
        size_t pos = projectRoot.find("\\build\\");
        if (pos != std::string::npos) {
            projectRoot = projectRoot.substr(0, pos);
            searchPaths.push_back(projectRoot + "\\kernel\\vanity.cl");
        }
        // 也尝试 build/Release -> build -> 项目根目录
        pos = projectRoot.find_last_of("\\");
        if (pos != std::string::npos) {
            std::string parent = projectRoot.substr(0, pos);
            searchPaths.push_back(parent + "\\kernel\\vanity.cl");
        }
    }
#endif
    
    std::ifstream file;
    bool found = false;
    for (const auto& path : searchPaths) {
        file.open(path);
        if (file.is_open()) {
            found = true;
            break;
        }
    }
    
    if (!found) {
        std::cerr << "Failed to open vanity.cl kernel file" << std::endl;
        std::cerr << "Searched in:" << std::endl;
        for (const auto& path : searchPaths) {
            std::cerr << "  - " << path << std::endl;
        }
        return false;
    }

    std::stringstream buffer;
    buffer << file.rdbuf();
    std::string source = buffer.str();
    const char* sourceStr = source.c_str();
    size_t sourceSize = source.size();

    cl_int err;
    m_program = clCreateProgramWithSource(m_context, 1, &sourceStr, &sourceSize, &err);
    if (err != CL_SUCCESS) {
        std::cerr << "Failed to create program: " << err << std::endl;
        return false;
    }

    err = clBuildProgram(m_program, 1, &m_deviceId, "-cl-std=CL1.2", nullptr, nullptr);
    if (err != CL_SUCCESS) {
        char log[4096];
        clGetProgramBuildInfo(m_program, m_deviceId, CL_PROGRAM_BUILD_LOG, sizeof(log), log, nullptr);
        std::cerr << "Build failed: " << log << std::endl;
        return false;
    }

    m_kernel = clCreateKernel(m_program, "vanity", &err);
    if (err != CL_SUCCESS) {
        std::cerr << "Failed to create kernel: " << err << std::endl;
        return false;
    }

    return true;
}
#endif

bool Dispatcher::Device::init(const std::string& prefix) {
    MatchRule rule;
    rule.prefix = prefix;
    rule.prefixLength = prefix.length();
    m_targetCount = 1;
    return init(rule);
}

bool Dispatcher::Device::init(const MatchRule& rule) {
    m_rule = rule;
    if (!m_rule.prefix.empty()) {
        m_prefix = m_rule.prefix;
    } else if (!m_rule.prefixPattern.empty()) {
        m_prefix = m_rule.prefixPattern;
    } else {
        m_prefix = "T";
    }
    
#ifdef HAVE_OPENCL
    if (!createContext()) {
        return false;
    }

    if (!loadKernel()) {
        return false;
    }

    // 创建缓冲区
    cl_int err;
    const size_t numWorkItems = 256 * 256; // 65536 个工作项
    
    m_seedBuffer = clCreateBuffer(m_context, CL_MEM_READ_WRITE, sizeof(cl_ulong4) * numWorkItems, nullptr, &err);
    if (err != CL_SUCCESS) {
        std::cerr << "Failed to create seed buffer: " << err << std::endl;
        return false;
    }

    m_resultBuffer = clCreateBuffer(m_context, CL_MEM_READ_WRITE, sizeof(cl_ulong4) * numWorkItems, nullptr, &err);
    if (err != CL_SUCCESS) {
        std::cerr << "Failed to create result buffer: " << err << std::endl;
        return false;
    }
    
    // 创建私钥、公钥和地址缓冲区
    m_privateKeyBuffer = clCreateBuffer(m_context, CL_MEM_READ_WRITE, 32 * numWorkItems, nullptr, &err);
    if (err != CL_SUCCESS) {
        std::cerr << "Failed to create private key buffer: " << err << std::endl;
        return false;
    }
    
    m_publicKeyBuffer = clCreateBuffer(m_context, CL_MEM_READ_WRITE, 64 * numWorkItems, nullptr, &err);
    if (err != CL_SUCCESS) {
        std::cerr << "Failed to create public key buffer: " << err << std::endl;
        return false;
    }
    
    m_addressBuffer = clCreateBuffer(m_context, CL_MEM_READ_WRITE, 20 * numWorkItems, nullptr, &err);
    if (err != CL_SUCCESS) {
        std::cerr << "Failed to create address buffer: " << err << std::endl;
        return false;
    }
    
    m_foundFlagBuffer = clCreateBuffer(m_context, CL_MEM_READ_WRITE, sizeof(cl_uint) * numWorkItems, nullptr, &err);
    if (err != CL_SUCCESS) {
        std::cerr << "Failed to create found flag buffer: " << err << std::endl;
        return false;
    }
    
    std::string prefixToUse = m_prefix;
    m_prefixBuffer = clCreateBuffer(m_context, CL_MEM_READ_ONLY, prefixToUse.length(), nullptr, &err);
    if (err != CL_SUCCESS) {
        std::cerr << "Failed to create prefix buffer: " << err << std::endl;
        return false;
    }
    
    // 写入前缀
    err = clEnqueueWriteBuffer(m_queue, m_prefixBuffer, CL_TRUE, 0, prefixToUse.length(), prefixToUse.c_str(), 0, nullptr, nullptr);
    if (err != CL_SUCCESS) {
        std::cerr << "Failed to write prefix buffer: " << err << std::endl;
        return false;
    }
    
    m_numWorkItems = numWorkItems;
#else
    // CPU mode: simple initialization
    std::cout << "Warning: Using CPU mode (OpenCL not found)" << std::endl;
#endif

    return true;
}

void Dispatcher::Device::run() {
    runBatch(1);
}

void Dispatcher::Device::runBatch(size_t count) {
    m_running = true;
    m_found = false;
    m_targetCount = count;
    m_results.clear();

#ifdef HAVE_OPENCL
    std::cout << "GPU mode: Generating addresses..." << std::endl;
    
    cl_int err;
    size_t globalWorkSize = m_numWorkItems;
    size_t localWorkSize = m_localWorkSize;
    
    // 准备种子数组
    std::vector<cl_ulong4> seeds(m_numWorkItems);
    for (size_t i = 0; i < m_numWorkItems; i++) {
        seeds[i] = createSeed();
    }
    
    // 写入种子
    err = clEnqueueWriteBuffer(m_queue, m_seedBuffer, CL_TRUE, 0, sizeof(cl_ulong4) * m_numWorkItems, seeds.data(), 0, nullptr, nullptr);
    if (err != CL_SUCCESS) {
        std::cerr << "Failed to write seed buffer: " << err << std::endl;
        return;
    }
    
    // 设置内核参数
    cl_uint prefixLen = static_cast<cl_uint>(m_prefix.length());
    err = clSetKernelArg(m_kernel, 0, sizeof(cl_mem), &m_seedBuffer);
    err |= clSetKernelArg(m_kernel, 1, sizeof(cl_mem), &m_resultBuffer);
    err |= clSetKernelArg(m_kernel, 2, sizeof(cl_mem), &m_privateKeyBuffer);
    err |= clSetKernelArg(m_kernel, 3, sizeof(cl_mem), &m_publicKeyBuffer);
    err |= clSetKernelArg(m_kernel, 4, sizeof(cl_mem), &m_addressBuffer);
    err |= clSetKernelArg(m_kernel, 5, sizeof(cl_mem), &m_foundFlagBuffer);
    err |= clSetKernelArg(m_kernel, 6, sizeof(cl_mem), &m_prefixBuffer);
    err |= clSetKernelArg(m_kernel, 7, sizeof(cl_uint), &prefixLen);
    err |= clSetKernelArg(m_kernel, 8, sizeof(cl_uint), &m_numWorkItems);
    
    if (err != CL_SUCCESS) {
        std::cerr << "Failed to set kernel arguments: " << err << std::endl;
        return;
    }
    
    uint64_t totalAttempts = 0;
    auto startTime = std::chrono::steady_clock::now();
    
    while (m_running && !m_found) {
        // 更新种子
        for (size_t i = 0; i < m_numWorkItems; i++) {
            seeds[i] = createSeed();
        }
        clEnqueueWriteBuffer(m_queue, m_seedBuffer, CL_FALSE, 0, sizeof(cl_ulong4) * m_numWorkItems, seeds.data(), 0, nullptr, nullptr);

        // 执行内核
        err = clEnqueueNDRangeKernel(m_queue, m_kernel, 1, nullptr, &globalWorkSize, &localWorkSize, 0, nullptr, nullptr);
        if (err != CL_SUCCESS) {
            std::cerr << "Failed to enqueue kernel: " << err << std::endl;
            break;
        }

        // 读取地址和私钥
        std::vector<uint8_t> addresses(20 * m_numWorkItems);
        std::vector<uint8_t> privateKeys(32 * m_numWorkItems);
        err = clEnqueueReadBuffer(m_queue, m_addressBuffer, CL_TRUE, 0, 20 * m_numWorkItems, addresses.data(), 0, nullptr, nullptr);
        err |= clEnqueueReadBuffer(m_queue, m_privateKeyBuffer, CL_TRUE, 0, 32 * m_numWorkItems, privateKeys.data(), 0, nullptr, nullptr);
        
        if (err != CL_SUCCESS) {
            std::cerr << "Failed to read buffers: " << err << std::endl;
            break;
        }

        // 在 CPU 端从私钥生成完整地址（secp256k1 + keccak + base58）
        for (size_t i = 0; i < m_numWorkItems && !m_found; i++) {
            std::vector<uint8_t> privateKey(32);
            std::copy(privateKeys.begin() + i * 32, privateKeys.begin() + (i + 1) * 32, privateKey.begin());

            std::string address = Address::fromPrivateKey(privateKey);
            
            // 检查是否匹配规则
            bool matched = false;
            if (!m_rule.prefix.empty() || !m_rule.suffix.empty() || !m_rule.prefixPattern.empty()) {
                // 使用匹配规则
                if (!address.empty()) {
                    bool prefixMatch = m_rule.prefix.empty() || Address::matchesPrefix(address, m_rule.prefix);
                    bool suffixMatch = m_rule.suffix.empty() || Address::matchesSuffix(address, m_rule.suffix);
                    bool patternMatch = m_rule.prefixPattern.empty() || 
                        (address.length() >= m_rule.prefixLength && 
                         address.substr(0, m_rule.prefixLength) == m_rule.prefixPattern);
                    
                    matched = prefixMatch && suffixMatch && patternMatch;
                }
            } else {
                // 使用简单前缀匹配
                matched = !address.empty() && Address::matchesPrefix(address, m_prefix);
            }
            
            if (matched) {
                Result result;
                result.found = true;
                result.address = address;
                
                // 将私钥转换为十六进制
                std::stringstream ss;
                for (uint8_t byte : privateKey) {
                    ss << std::hex << std::setw(2) << std::setfill('0') << static_cast<int>(byte);
                }
                result.privateKey = ss.str();
                
                m_results.push_back(result);
                
                if (m_results.size() == 1) {
                    m_result = result;
                }
                
                std::cout << "\nFound matching address #" << m_results.size() << " after " 
                          << totalAttempts + i << " attempts: " << address << std::endl;
                
                if (m_results.size() >= m_targetCount) {
                    m_found = true;
                    break;
                }
            }
        }
        
        totalAttempts += m_numWorkItems;
        
        // 每批显示进度
        if (totalAttempts % (m_numWorkItems * 10) == 0) {
            auto currentTime = std::chrono::steady_clock::now();
            auto elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(currentTime - startTime).count();
            double rate = (elapsed > 0) ? (totalAttempts * 1000.0 / elapsed) : 0;
            std::cout << "\rGPU Attempts: " << totalAttempts << " | Rate: " << std::fixed << std::setprecision(0) 
                      << rate << " addr/s" << std::flush;
        }
    }
#else
    // CPU mode: address generation
    std::cout << "CPU mode: Generating addresses..." << std::endl;
    
    // 初始化随机数生成器（只创建一次，提高性能）
    std::random_device rd;
    std::mt19937_64 gen(rd());
    std::uniform_int_distribution<unsigned int> dis(0, 255);
    
    uint64_t attemptCount = 0;
    int printInterval = 10000; // 每10000次打印一次进度
    auto startTime = std::chrono::steady_clock::now();
    
    while (m_running && !m_found) {
        // 生成随机私钥
        std::vector<uint8_t> privateKey(32);
        for (auto& byte : privateKey) {
            byte = static_cast<uint8_t>(dis(gen));
        }
        
        // 生成地址
        std::string address = Address::fromPrivateKey(privateKey);
        
        // 打印进度
        if (attemptCount > 0 && attemptCount % printInterval == 0) {
            auto currentTime = std::chrono::steady_clock::now();
            auto elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(currentTime - startTime).count();
            double rate = (elapsed > 0) ? (attemptCount * 1000.0 / elapsed) : 0;
            std::cout << "\rAttempts: " << attemptCount << " | Rate: " << std::fixed << std::setprecision(0) 
                      << rate << " addr/s | Found: " << m_results.size() << "/" << m_targetCount 
                      << " | Last: " << (address.length() > 10 ? address.substr(0, 10) + "..." : address) << std::flush;
        }
        
        // 检查是否匹配规则
        bool matched = false;
        if (!m_rule.prefix.empty() || !m_rule.suffix.empty() || !m_rule.prefixPattern.empty()) {
            // 使用匹配规则
            if (!address.empty()) {
                bool prefixMatch = m_rule.prefix.empty() || Address::matchesPrefix(address, m_rule.prefix);
                bool suffixMatch = m_rule.suffix.empty() || Address::matchesSuffix(address, m_rule.suffix);
                bool patternMatch = m_rule.prefixPattern.empty() || 
                    (address.length() >= m_rule.prefixLength && 
                     address.substr(0, m_rule.prefixLength) == m_rule.prefixPattern);
                
                matched = prefixMatch && suffixMatch && patternMatch;
            }
        } else {
            // 使用简单前缀匹配
            matched = !address.empty() && Address::matchesPrefix(address, m_prefix);
        }
        
        if (matched) {
            Result result;
            result.found = true;
            result.address = address;
            
            // 将私钥转换为十六进制
            std::stringstream ss;
            for (uint8_t byte : privateKey) {
                ss << std::hex << std::setw(2) << std::setfill('0') << static_cast<int>(byte);
            }
            result.privateKey = ss.str();
            
            m_results.push_back(result);
            
            if (m_results.size() == 1) {
                m_result = result;
            }
            
            auto endTime = std::chrono::steady_clock::now();
            auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(endTime - startTime).count();
            std::cout << "\nFound matching address #" << m_results.size() << " after " << attemptCount 
                      << " attempts (" << duration << " ms): " << address << std::endl;
            
            if (m_results.size() >= m_targetCount) {
                m_found = true;
                break;
            }
        }
        
        attemptCount++;
        
        // 避免CPU占用过高
        if (attemptCount % 100 == 0) {
            std::this_thread::sleep_for(std::chrono::milliseconds(1));
        }
    }
    
    if (!m_found) {
        std::cout << "\nStopped after " << attemptCount << " attempts" << std::endl;
    }
#endif
}

bool Dispatcher::Device::init(const MatchRule& rule, size_t threads) {
    m_rule = rule;
    if (!m_rule.prefix.empty()) {
        m_prefix = m_rule.prefix;
    } else if (!m_rule.prefixPattern.empty()) {
        m_prefix = m_rule.prefixPattern;
    } else {
        m_prefix = "T";
    }

#ifdef HAVE_OPENCL
    if (!createContext()) {
        return false;
    }

    if (!loadKernel()) {
        return false;
    }

    cl_int err;

    size_t maxWorkGroup = 0;
    err = clGetDeviceInfo(m_deviceId, CL_DEVICE_MAX_WORK_GROUP_SIZE, sizeof(size_t), &maxWorkGroup, nullptr);
    if (err != CL_SUCCESS || maxWorkGroup == 0) {
        maxWorkGroup = 256;
    }
    m_localWorkSize = (maxWorkGroup < (size_t)256 ? maxWorkGroup : (size_t)256);

    const size_t defaultWorkItems = 256 * 256;
    if (threads > 0) {
        size_t rem = threads % m_localWorkSize;
        m_numWorkItems = rem == 0 ? threads : (threads + m_localWorkSize - rem);
    } else {
        m_numWorkItems = defaultWorkItems;
    }

    m_seedBuffer = clCreateBuffer(m_context, CL_MEM_READ_WRITE, sizeof(cl_ulong4) * m_numWorkItems, nullptr, &err);
    if (err != CL_SUCCESS) {
        std::cerr << "Failed to create seed buffer: " << err << std::endl;
        return false;
    }

    m_resultBuffer = clCreateBuffer(m_context, CL_MEM_READ_WRITE, sizeof(cl_ulong4) * m_numWorkItems, nullptr, &err);
    if (err != CL_SUCCESS) {
        std::cerr << "Failed to create result buffer: " << err << std::endl;
        return false;
    }

    m_privateKeyBuffer = clCreateBuffer(m_context, CL_MEM_READ_WRITE, 32 * m_numWorkItems, nullptr, &err);
    if (err != CL_SUCCESS) {
        std::cerr << "Failed to create private key buffer: " << err << std::endl;
        return false;
    }

    m_publicKeyBuffer = clCreateBuffer(m_context, CL_MEM_READ_WRITE, 64 * m_numWorkItems, nullptr, &err);
    if (err != CL_SUCCESS) {
        std::cerr << "Failed to create public key buffer: " << err << std::endl;
        return false;
    }

    m_addressBuffer = clCreateBuffer(m_context, CL_MEM_READ_WRITE, 20 * m_numWorkItems, nullptr, &err);
    if (err != CL_SUCCESS) {
        std::cerr << "Failed to create address buffer: " << err << std::endl;
        return false;
    }

    m_foundFlagBuffer = clCreateBuffer(m_context, CL_MEM_READ_WRITE, sizeof(cl_uint) * m_numWorkItems, nullptr, &err);
    if (err != CL_SUCCESS) {
        std::cerr << "Failed to create found flag buffer: " << err << std::endl;
        return false;
    }

    std::string prefixToUse = m_prefix;
    m_prefixBuffer = clCreateBuffer(m_context, CL_MEM_READ_ONLY, prefixToUse.length(), nullptr, &err);
    if (err != CL_SUCCESS) {
        std::cerr << "Failed to create prefix buffer: " << err << std::endl;
        return false;
    }

    err = clEnqueueWriteBuffer(m_queue, m_prefixBuffer, CL_TRUE, 0, prefixToUse.length(), prefixToUse.c_str(), 0, nullptr, nullptr);
    if (err != CL_SUCCESS) {
        std::cerr << "Failed to write prefix buffer: " << err << std::endl;
        return false;
    }

    std::cout << "OpenCL config => global: " << m_numWorkItems << ", local: " << m_localWorkSize << std::endl;
    return true;
#else
    std::cout << "Warning: Using CPU mode (OpenCL not found)" << std::endl;
    return true;
#endif
}

void Dispatcher::Device::stop() {
    m_running = false;
}

#ifdef HAVE_OPENCL
void Dispatcher::Device::cleanup() {
    if (m_prefixBuffer) {
        clReleaseMemObject(m_prefixBuffer);
        m_prefixBuffer = nullptr;
    }
    if (m_foundFlagBuffer) {
        clReleaseMemObject(m_foundFlagBuffer);
        m_foundFlagBuffer = nullptr;
    }
    if (m_addressBuffer) {
        clReleaseMemObject(m_addressBuffer);
        m_addressBuffer = nullptr;
    }
    if (m_publicKeyBuffer) {
        clReleaseMemObject(m_publicKeyBuffer);
        m_publicKeyBuffer = nullptr;
    }
    if (m_privateKeyBuffer) {
        clReleaseMemObject(m_privateKeyBuffer);
        m_privateKeyBuffer = nullptr;
    }
    if (m_resultBuffer) {
        clReleaseMemObject(m_resultBuffer);
        m_resultBuffer = nullptr;
    }
    if (m_seedBuffer) {
        clReleaseMemObject(m_seedBuffer);
        m_seedBuffer = nullptr;
    }
    if (m_kernel) {
        clReleaseKernel(m_kernel);
        m_kernel = nullptr;
    }
    if (m_program) {
        clReleaseProgram(m_program);
        m_program = nullptr;
    }
    if (m_queue) {
        clReleaseCommandQueue(m_queue);
        m_queue = nullptr;
    }
    if (m_context) {
        clReleaseContext(m_context);
        m_context = nullptr;
    }
}
#else
void Dispatcher::Device::cleanup() {
    // CPU 模式无需清理
}
#endif

#ifdef HAVE_OPENCL
bool Dispatcher::tryInitOpenClGpu(int deviceId, size_t threadOverride) {
    std::vector<std::pair<cl_platform_id, cl_device_id>> gpus;
    if (!collectOpenClGpus(gpus) || gpus.empty()) {
        std::cerr << "No OpenCL GPU devices found" << std::endl;
        return false;
    }
    if (deviceId < 0 || static_cast<size_t>(deviceId) >= gpus.size()) {
        std::cerr << "Invalid GPU device ID " << deviceId << ". Use --list-devices; "
                  << gpus.size() << " GPU(s) available (indices 0-" << (gpus.size() - 1) << ")" << std::endl;
        return false;
    }

    cl_platform_id plat = gpus[static_cast<size_t>(deviceId)].first;
    cl_device_id dev = gpus[static_cast<size_t>(deviceId)].second;
    auto device = std::make_unique<Device>(dev);
    bool ok = (threadOverride > 0) ? device->init(m_rule, threadOverride) : device->init(m_rule);
    if (!ok)
        return false;

    char platName[256] = {0};
    char devName[512] = {0};
    char vendor[256] = {0};
    clGetPlatformInfo(plat, CL_PLATFORM_NAME, sizeof(platName), platName, nullptr);
    clGetDeviceInfo(dev, CL_DEVICE_NAME, sizeof(devName), devName, nullptr);
    clGetDeviceInfo(dev, CL_DEVICE_VENDOR, sizeof(vendor), vendor, nullptr);

    m_accelerationSummary = std::string("[GPU/OpenCL] device #") + std::to_string(deviceId)
        + " | " + vendor + " " + devName + " | " + platName;
    if (threadOverride > 0)
        m_accelerationSummary += " | -t " + std::to_string(threadOverride);
    else
        m_accelerationSummary += " | batch: auto";

    m_devices.push_back(std::move(device));
    return true;
}
#endif

int Dispatcher::listAcceleratorDevices(std::ostream& os) {
#ifdef HAVE_OPENCL
    std::vector<std::pair<cl_platform_id, cl_device_id>> gpus;
    if (!collectOpenClGpus(gpus)) {
        os << "OpenCL: failed to enumerate platforms.\n";
        return 0;
    }
    if (gpus.empty()) {
        os << "OpenCL: no GPU devices found (check drivers / GPU).\n";
        return 0;
    }
    os << "OpenCL GPU devices (use -d <index>):\n";
    for (size_t i = 0; i < gpus.size(); ++i) {
        char pname[256] = {0};
        char devName[512] = {0};
        char vendor[256] = {0};
        clGetPlatformInfo(gpus[i].first, CL_PLATFORM_NAME, sizeof(pname), pname, nullptr);
        clGetDeviceInfo(gpus[i].second, CL_DEVICE_NAME, sizeof(devName), devName, nullptr);
        clGetDeviceInfo(gpus[i].second, CL_DEVICE_VENDOR, sizeof(vendor), vendor, nullptr);
        os << "  [" << i << "] " << vendor << " " << devName << "\n";
        os << "       platform: " << pname << "\n";
    }
    return static_cast<int>(gpus.size());
#else
    os << "This executable was built without OpenCL: no GPU acceleration or device listing.\n";
    os << "Rebuild with CMake detecting OpenCL (e.g. CUDA Toolkit headers + OpenCL.lib).\n";
    return -1;
#endif
}

Dispatcher::Dispatcher() : m_running(false) {
}

Dispatcher::~Dispatcher() {
    stop();
}

bool Dispatcher::init(const std::string& prefix, int deviceId) {
    MatchRule rule;
    rule.prefix = prefix;
    rule.prefixLength = prefix.length();
    return init(rule, deviceId);
}

bool Dispatcher::init(const MatchRule& rule, int deviceId) {
    m_rule = rule;
    if (!m_rule.prefix.empty()) {
        m_prefix = m_rule.prefix;
    } else if (!m_rule.prefixPattern.empty()) {
        m_prefix = m_rule.prefixPattern;
    } else {
        m_prefix = "T";
    }
    m_targetCount = 1;

#ifdef HAVE_OPENCL
    return tryInitOpenClGpu(deviceId, 0);
#else
    auto device = std::make_unique<Device>(nullptr);
    if (device->init(m_rule)) {
        m_accelerationSummary = "[CPU only] Built without OpenCL — install OpenCL SDK and rebuild for GPU.";
        m_devices.push_back(std::move(device));
        return true;
    }
    return false;
#endif
}

bool Dispatcher::init(const MatchRule& rule, int deviceId, size_t threads) {
    m_rule = rule;
    if (!m_rule.prefix.empty()) {
        m_prefix = m_rule.prefix;
    } else if (!m_rule.prefixPattern.empty()) {
        m_prefix = m_rule.prefixPattern;
    } else {
        m_prefix = "T";
    }
    m_targetCount = 1;

#ifdef HAVE_OPENCL
    return tryInitOpenClGpu(deviceId, threads);
#else
    auto device = std::make_unique<Device>(nullptr);
    if (device->init(m_rule)) {
        m_accelerationSummary = "[CPU only] Built without OpenCL — install OpenCL SDK and rebuild for GPU.";
        m_devices.push_back(std::move(device));
        return true;
    }
    return false;
#endif
}

void Dispatcher::run() {
    m_running = true;
    m_targetCount = 1;
    if (!m_devices.empty()) {
        m_devices[0]->setTargetCount(m_targetCount);
        m_devices[0]->run();
        m_result = m_devices[0]->getResult();
        m_results = m_devices[0]->getResults();
    }
}

void Dispatcher::runBatch(size_t count) {
    m_running = true;
    m_targetCount = count;
    if (!m_devices.empty()) {
        m_devices[0]->setTargetCount(m_targetCount);
        m_devices[0]->runBatch(count);
        m_results = m_devices[0]->getResults();
        if (!m_results.empty()) {
            m_result = m_results[0];
        }
    }
}

void Dispatcher::stop() {
    m_running = false;
    for (auto& device : m_devices) {
        device->stop();
    }
}

} // namespace trc20tools

