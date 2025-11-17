#pragma once

#include <string>

namespace trc20tools {

// 地址匹配规则
struct MatchRule {
    std::string prefix;      // 前缀匹配（如 "T"）
    std::string suffix;      // 后缀匹配（如 "555555", "888888"）
    std::string prefixPattern; // 前缀模式（如 "T1" 表示前2位必须是 "T1"）
    size_t prefixLength = 0;  // 前缀匹配长度（0表示不限制）
    
    // 检查地址是否匹配规则
    bool matches(const std::string& address) const;
    
    // 从字符串解析规则（格式：prefix[:suffix] 或 prefix[:prefixPattern]）
    static MatchRule parse(const std::string& ruleStr);
    
    // 获取规则描述
    std::string toString() const;
};

} // namespace trc20tools

