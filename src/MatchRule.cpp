#include "MatchRule.hpp"
#include <sstream>
#include <algorithm>

namespace trc20tools {

bool MatchRule::matches(const std::string& address) const {
    if (address.empty()) {
        return false;
    }
    
    // 检查前缀
    if (!prefix.empty()) {
        if (address.length() < prefix.length()) {
            return false;
        }
        if (address.substr(0, prefix.length()) != prefix) {
            return false;
        }
    }
    
    // 检查前缀模式（指定前几位）
    if (!prefixPattern.empty() && prefixLength > 0) {
        if (address.length() < prefixLength) {
            return false;
        }
        if (address.substr(0, prefixLength) != prefixPattern) {
            return false;
        }
    }
    
    // 检查后缀
    if (!suffix.empty()) {
        if (address.length() < suffix.length()) {
            return false;
        }
        size_t suffixStart = address.length() - suffix.length();
        if (address.substr(suffixStart) != suffix) {
            return false;
        }
    }
    
    return true;
}

MatchRule MatchRule::parse(const std::string& ruleStr) {
    MatchRule rule;
    
    if (ruleStr.empty()) {
        return rule;
    }
    
    // 解析格式：prefix[:suffix] 或 prefix[:prefixPattern]
    // 例如：T:555555 或 T1:888888 或 T1::T12（前缀模式）
    
    size_t colonPos = ruleStr.find(':');
    if (colonPos == std::string::npos) {
        // 只有前缀
        rule.prefix = ruleStr;
        rule.prefixLength = ruleStr.length();
    } else {
        // 有前缀和后续规则
        rule.prefix = ruleStr.substr(0, colonPos);
        rule.prefixLength = rule.prefix.length();
        
        std::string rest = ruleStr.substr(colonPos + 1);
        
        // 检查是否是前缀模式（双冒号）
        size_t doubleColonPos = rest.find("::");
        if (doubleColonPos != std::string::npos) {
            // 前缀模式：T1::T12 表示前2位必须是T1，前3位必须是T12
            rule.prefixPattern = rest.substr(doubleColonPos + 2);
            if (rule.prefixPattern.length() > rule.prefixLength) {
                rule.prefixLength = rule.prefixPattern.length();
            }
        } else if (!rest.empty()) {
            // 后缀匹配
            rule.suffix = rest;
        }
    }
    
    return rule;
}

std::string MatchRule::toString() const {
    std::ostringstream oss;
    
    if (!prefixPattern.empty()) {
        oss << prefixPattern;
        if (!suffix.empty()) {
            oss << " (suffix: " << suffix << ")";
        }
    } else if (!prefix.empty()) {
        oss << prefix;
        if (!suffix.empty()) {
            oss << " (suffix: " << suffix << ")";
        }
    } else if (!suffix.empty()) {
        oss << "suffix: " << suffix;
    } else {
        oss << "any";
    }
    
    return oss.str();
}

} // namespace trc20tools

