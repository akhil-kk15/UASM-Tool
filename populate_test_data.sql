-- Add deterministic test data without deleting or modifying existing records.
-- The statements bring the database to 500 employees and 400 uniforms.

BEGIN TRANSACTION;

-- Give every employee a stable five-digit ID while preserving issue history.
CREATE TEMP TABLE employee_id_map AS
SELECT id AS old_id,
       32000 + ROW_NUMBER() OVER (ORDER BY id) AS new_id
FROM employees;

UPDATE uniform_issues
SET employee_id = -employee_id;

UPDATE employees
SET id = -id;

UPDATE employees
SET id = (
    SELECT new_id
    FROM employee_id_map
    WHERE old_id = -employees.id
);

UPDATE uniform_issues
SET employee_id = (
    SELECT new_id
    FROM employee_id_map
    WHERE old_id = -uniform_issues.employee_id
);

DROP TABLE employee_id_map;

UPDATE sqlite_sequence
SET seq = (SELECT COALESCE(MAX(id), 0) FROM employees)
WHERE name = 'employees';

WITH RECURSIVE sequence(number) AS (
    SELECT 1
    UNION ALL
    SELECT number + 1
    FROM sequence
    WHERE number < 500
),
employee_data AS (
    SELECT
        number,
        CASE ((number - 1) % 5)
            WHEN 0 THEN 'Team Alpha'
            WHEN 1 THEN 'Team Beta'
            WHEN 2 THEN 'Team Gamma'
            WHEN 3 THEN 'Team Delta'
            ELSE 'Studio Live'
        END AS team,
        CASE ((number - 1) % 4)
            WHEN 0 THEN 'S'
            WHEN 1 THEN 'M'
            WHEN 2 THEN 'L'
            ELSE 'XL'
        END AS uniform_size,
        CASE ((number - 1) % 3)
            WHEN 0 THEN 'Dealer'
            WHEN 1 THEN 'Both'
            ELSE 'Game Show Host'
        END AS role_type
    FROM sequence
)
INSERT INTO employees (
    name, department, designation, uniform_size, email, phone, role_type
)
SELECT
    'Test Employee ' || printf('%03d', employee_data.number),
    employee_data.team,
    CASE employee_data.role_type
        WHEN 'Game Show Host' THEN 'Game Show Host'
        WHEN 'Both' THEN 'Host / Dealer'
        ELSE 'Dealer'
    END,
    employee_data.uniform_size,
    'test.employee.' || printf('%03d', employee_data.number) || '@office.com',
    '555-9' || printf('%04d', employee_data.number),
    employee_data.role_type
FROM employee_data
WHERE employee_data.number > 24
  AND (SELECT COUNT(*) FROM employees) < 500
  AND NOT EXISTS (
      SELECT 1
      FROM employees existing
      WHERE existing.email =
            'test.employee.' || printf('%03d', employee_data.number) || '@office.com'
  );

WITH RECURSIVE sequence(number) AS (
    SELECT 1
    UNION ALL
    SELECT number + 1
    FROM sequence
    WHERE number < 400
),
uniform_data AS (
    SELECT
        number,
        CASE ((number - 1) % 5)
            WHEN 0 THEN 'Team Alpha'
            WHEN 1 THEN 'Team Beta'
            WHEN 2 THEN 'Team Gamma'
            WHEN 3 THEN 'Team Delta'
            ELSE 'Studio Live'
        END AS team,
        CASE ((number - 1) % 4)
            WHEN 0 THEN 'S'
            WHEN 1 THEN 'M'
            WHEN 2 THEN 'L'
            ELSE 'XL'
        END AS size
    FROM sequence
)
INSERT INTO uniforms (type, quantity, size, color, description, team)
SELECT
    CASE uniform_data.team
        WHEN 'Team Alpha' THEN 'Alpha Vest'
        WHEN 'Team Beta' THEN 'Beta Shirt'
        WHEN 'Team Gamma' THEN 'Gamma Suit'
        WHEN 'Team Delta' THEN 'Delta Polo'
        ELSE 'Studio Gold'
    END,
    4 + (uniform_data.number % 9),
    uniform_data.size,
    CASE uniform_data.team
        WHEN 'Team Alpha' THEN 'Navy Blue'
        WHEN 'Team Beta' THEN 'White / Black Trim'
        WHEN 'Team Gamma' THEN 'Charcoal Gray'
        WHEN 'Team Delta' THEN 'Burgundy'
        ELSE 'Gold & Black'
    END,
    'Test inventory item ' || printf('%03d', uniform_data.number),
    uniform_data.team
FROM uniform_data
WHERE uniform_data.number > 15
  AND (SELECT COUNT(*) FROM uniforms) < 400
  AND NOT EXISTS (
      SELECT 1
      FROM uniforms existing
      WHERE existing.description =
            'Test inventory item ' || printf('%03d', uniform_data.number)
  );

COMMIT;
