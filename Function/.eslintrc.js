module.exports = {
  root: true,
  env: {
    es6: true,
    node: true,
  },
  extends: [
    "eslint:recommended",
    "plugin:@typescript-eslint/recommended",
  ],
  parser: "@typescript-eslint/parser",
  parserOptions: {
    project: ["tsconfig.json", "tsconfig.dev.json"],
    tsconfigRootDir: __dirname,
  },
  ignorePatterns: [
    "/lib/**/*", // Ignore built files.
    "/node_modules/**/*", // Ignore node_modules.
    "config.example.js", // Ignore example config file.
  ],
  plugins: [
    "@typescript-eslint",
    "import",
  ],
  rules: {
    "quotes": ["error", "double"],
    "import/no-unresolved": 0,
    "max-len": ["error", { "code": 120 }], // Increase line length limit
    "comma-dangle": ["error", "always-multiline"], // Require trailing commas
    "no-trailing-spaces": "error", // No trailing spaces
    "no-multi-spaces": "error", // No multiple spaces
    "padded-blocks": ["error", "never"], // No padding in blocks
    "no-multiple-empty-lines": ["error", { "max": 2 }], // Max 2 empty lines
    "arrow-parens": ["error", "always"], // Always use parentheses in arrow functions
    "@typescript-eslint/no-explicit-any": "warn", // Warn about any type
    "@typescript-eslint/no-unused-vars": "error", // Error on unused variables
    "valid-jsdoc": "off", // Disable JSDoc validation for now
  },
};