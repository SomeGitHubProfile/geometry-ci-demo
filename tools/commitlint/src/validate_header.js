'use strict'

const registry = require('../scope_registry.json')

const allowedTypes = new Set(registry.types)
const scopes = new Map(Object.entries(registry.scopes))

const typePattern = /^[a-z][a-z0-9_-]*$/u
const scopePattern = /^[a-z][a-z0-9_-]*(?:\/[a-z][a-z0-9_-]*)*$/u

const maxSubjectLength = 127

function splitTypeGroups(expression) {
    const groups = []
    let start = 0
    let parenthesisDepth = 0

    if (expression.length && ['&', '(', ')'].includes(expression[0])) {
        throw new Error('Type groups must not start with "&", "(" or ")"')
    }

    for (let index = 1; index < expression.length; index += 1) {
        const character = expression[index]

        if (character === '(') {
            if (parenthesisDepth !== 0) {
                throw new Error('Nested parentheses are not allowed')
            }

            parenthesisDepth = 1
            continue
        }

        if (character === ')') {
            if (parenthesisDepth !== 1) {
                throw new Error('Unmatched closing parenthesis')
            }

            parenthesisDepth = 0
            continue
        }

        if (character !== '&' || parenthesisDepth !== 0) {
            continue
        }

        if (expression[index - 1] !== ' ' || expression[index + 1] !== ' ') {
            throw new Error('Type groups must be separated by " & "')
        }

        groups.push(expression.slice(start, index - 1))
        start = index + 2
        index += 1
    }

    if (parenthesisDepth !== 0) {
        throw new Error('Unclosed parenthesis')
    }

    groups.push(expression.slice(start))

    if (groups.some(group => group.length === 0 || group.trim() !== group)) {
        throw new Error('Empty groups or unnecessary whitespace are not allowed')
    }
    return groups
}

function parseTypeGroup(group) {
    const match = /^([a-z][a-z0-9_-]*)(?:\(([^()]*)\))?$/u.exec(group)
    if (match === null) {
        throw new Error(`Invalid type group: "${group}"`)
    }

    const [, type, scopeExpression] = match
    if (!typePattern.test(type) || !allowedTypes.has(type)) {
        throw new Error(`Unknown commit type: "${type}"`)
    }

    if (scopeExpression === undefined) {
        return {type, scopes: []}
    }

    if (scopeExpression.length === 0) {
        throw new Error(`Scope list for "${type}" must not be empty`)
    }

    const scopeNames = scopeExpression.split(' & ')
    if (scopeNames.length === 1 && scopeExpression.includes('&') || scopeNames.join(' & ') !== scopeExpression) {
        throw new Error(`Scopes in "${group}" must be separated by " & "`)
    }

    if (scopeNames.some(scope => !scopePattern.test(scope))) {
        throw new Error(`Invalid scope syntax in "${group}"`)
    }

    const duplicateScopes = scopeNames.filter((scope, index) => scopeNames.indexOf(scope) !== index)
    if (duplicateScopes.length > 0) {
        throw new Error(`Duplicate scope in "${group}": ${duplicateScopes[0]}`)
    }

    for (const scope of scopeNames) {
        if (!scopes.has(scope)) {
            throw new Error(`Unknown scope: "${scope}"`)
        }
    }

    if (scopeNames.length > 1 && scopeNames.some(scope => scopes.get(scope).interface)) {
        throw new Error(`Interface scopes must be used alone: ${scopeNames.join(' & ')}`)
    }
    return {type, scopes: scopeNames}
}

function validateSubject(subject) {
    const errors = []
    if (subject.length === 0 || subject.trim() !== subject) {
        errors.push('Subject must be non-empty and must not have leading/trailing whitespace')
        return errors
    }

    if ([...subject].length > maxSubjectLength) {
        errors.push(`Subject must not exceed ${maxSubjectLength} characters`)
    }

    if (!/^[a-z]/.test(subject)) {
        errors.push('Subject must start with a lowercase Latin letter (a-z)')
    }

    if (/(?!([A-Za-z]))\p{L}/u.test(subject)) {
        errors.push('Subject must contain only Latin letters (A-Z, a-z)')
    }

    if (subject.endsWith('.')) {
        errors.push('Subject must not end with a period')
    }
    return errors
}

function validateCommitHeader(header) {
    if (typeof header !== 'string' || header.length === 0) {
        return ['Commit header is empty']
    }

    const separatorIndex = header.indexOf(': ')
    if (separatorIndex <= 0) {
        return ['Expected "<type-group> & ...: <subject>"']
    }

    const expression = header.slice(0, separatorIndex)
    const subject = header.slice(separatorIndex + 2)
    const errors = []

    try {
        splitTypeGroups(expression).forEach(parseTypeGroup)
    } catch (error) {
        errors.push(error.message)
    }

    errors.push(...validateSubject(subject))
    return errors
}

module.exports = {validateCommitHeader}
