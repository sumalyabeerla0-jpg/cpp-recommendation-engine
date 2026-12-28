CREATE DATABASE IF NOT EXISTS recommendation_db;
USE recommendation_db;

DROP TABLE IF EXISTS interactions;
DROP TABLE IF EXISTS products;
DROP TABLE IF EXISTS users;

CREATE TABLE users (
    user_id INT PRIMARY KEY,
    user_name VARCHAR(100) NOT NULL
);

CREATE TABLE products (
    product_id INT PRIMARY KEY,
    product_name VARCHAR(150) NOT NULL,
    category VARCHAR(80) NOT NULL
);

CREATE TABLE interactions (
    interaction_id BIGINT PRIMARY KEY AUTO_INCREMENT,
    user_id INT NOT NULL,
    product_id INT NOT NULL,
    interaction_type ENUM('VIEW','CART','PURCHASE','RATING') NOT NULL,
    weight DECIMAL(8,2) NOT NULL,
    created_at TIMESTAMP DEFAULT CURRENT_TIMESTAMP,
    CONSTRAINT fk_interaction_user FOREIGN KEY (user_id) REFERENCES users(user_id),
    CONSTRAINT fk_interaction_product FOREIGN KEY (product_id) REFERENCES products(product_id),
    INDEX idx_interactions_user (user_id),
    INDEX idx_interactions_product (product_id)
);

INSERT INTO users VALUES
(101,'Aarav'),(102,'Diya'),(103,'Ishaan'),(104,'Mira'),(105,'Kabir');

INSERT INTO products VALUES
(501,'Mechanical Keyboard','Accessories'),
(502,'Wireless Mouse','Accessories'),
(503,'USB-C Hub','Accessories'),
(504,'Laptop Stand','Accessories'),
(505,'Noise Cancelling Headphones','Audio'),
(506,'Webcam','Accessories'),
(507,'Portable SSD','Storage'),
(508,'Bluetooth Speaker','Audio');

INSERT INTO interactions(user_id,product_id,interaction_type,weight) VALUES
(101,501,'PURCHASE',5),(101,502,'PURCHASE',5),(101,503,'VIEW',1),
(102,501,'PURCHASE',5),(102,502,'PURCHASE',4),(102,504,'PURCHASE',5),
(102,506,'VIEW',1),(103,501,'PURCHASE',5),(103,505,'PURCHASE',5),
(103,508,'VIEW',1),(104,502,'PURCHASE',5),(104,504,'PURCHASE',4),
(104,506,'PURCHASE',5),(105,501,'VIEW',1),(105,503,'PURCHASE',5),
(105,507,'PURCHASE',5),(105,505,'VIEW',1);
